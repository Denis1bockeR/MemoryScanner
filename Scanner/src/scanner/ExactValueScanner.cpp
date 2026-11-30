#include <algorithm>
#include <cstring>

#include "ExactValueScanner.h"
#include "../platform/IProcessMemory.h"

namespace core 
{
    namespace 
    {
        template <typename Fn>
        void forEachMatch(const uint8_t* buf, size_t bufLen,
            const std::vector<uint8_t>& pattern, Fn&& onMatch)
        {
            const size_t plen = pattern.size();
            if (plen == 0 || bufLen < plen) return;

            const uint8_t* p = pattern.data();
            const uint8_t first = p[0];
            size_t i = 0;

            while (i + plen <= bufLen) 
            {
                const void* found = std::memchr(buf + i, first, bufLen - i - plen + 1);
                if (!found) break;

                const size_t idx = static_cast<const uint8_t*>(found) - buf;
                if (std::memcmp(buf + idx, p, plen) == 0)
                    onMatch(idx);

                i = idx + 1;
            }
        }

        bool compareBytes(const std::vector<uint8_t>& currentBytes,
            const std::vector<uint8_t>& targetBytes,
            const std::vector<uint8_t>& previousBytes,
            ValueType type,
            ScanCompare cmp)
        {
            if (cmp == ScanCompare::Equal)    return currentBytes == targetBytes;
            if (cmp == ScanCompare::NotEqual) return currentBytes != targetBytes;

            if (currentBytes.empty() || currentBytes.size() > 8) return false;

            if (type == ValueType::Float || type == ValueType::Double) 
            {
                double cur = 0, tgt = 0, prev = 0;

                if (type == ValueType::Float) {
                    if (currentBytes.size() != sizeof(float)) return false;
                    float f; std::memcpy(&f, currentBytes.data(), sizeof(f)); cur = f;
                    if (!targetBytes.empty() && targetBytes.size() == sizeof(float)) 
                    {
                        float tf; std::memcpy(&tf, targetBytes.data(), sizeof(tf)); tgt = tf;
                    }
                    if (!previousBytes.empty() && previousBytes.size() == sizeof(float)) 
                    {
                        float pf; std::memcpy(&pf, previousBytes.data(), sizeof(pf)); prev = pf;
                    }
                }
                else 
                {
                    if (currentBytes.size() != sizeof(double)) return false;
                    std::memcpy(&cur, currentBytes.data(), sizeof(cur));
                    if (!targetBytes.empty() && targetBytes.size() == sizeof(double))
                        std::memcpy(&tgt, targetBytes.data(), sizeof(tgt));
                    if (!previousBytes.empty() && previousBytes.size() == sizeof(double))
                        std::memcpy(&prev, previousBytes.data(), sizeof(prev));
                }

                switch (cmp) {
                case ScanCompare::Greater:        return cur > tgt;
                case ScanCompare::Less:           return cur < tgt;
                case ScanCompare::GreaterOrEqual: return cur >= tgt;
                case ScanCompare::LessOrEqual:    return cur <= tgt;
                case ScanCompare::Changed:        return cur != prev;
                case ScanCompare::Unchanged:      return cur == prev;
                case ScanCompare::Increased:      return cur > prev;
                case ScanCompare::Decreased:      return cur < prev;
                default: return false;
                }
            }

            int64_t cur = 0, tgt = 0, prev = 0;
            std::memcpy(&cur, currentBytes.data(), currentBytes.size());
            if (!targetBytes.empty() && targetBytes.size() <= 8)
                std::memcpy(&tgt, targetBytes.data(), targetBytes.size());
            if (!previousBytes.empty() && previousBytes.size() <= 8)
                std::memcpy(&prev, previousBytes.data(), previousBytes.size());

            switch (cmp) {
            case ScanCompare::Greater:        return cur > tgt;
            case ScanCompare::Less:           return cur < tgt;
            case ScanCompare::GreaterOrEqual: return cur >= tgt;
            case ScanCompare::LessOrEqual:    return cur <= tgt;
            case ScanCompare::Changed:        return cur != prev;
            case ScanCompare::Unchanged:      return cur == prev;
            case ScanCompare::Increased:      return cur > prev;
            case ScanCompare::Decreased:      return cur < prev;
            default: return false;
            }
        }

    }

    std::vector<ScanResult> ExactValueScanner::firstScan(
        IProcessMemory& mem,
        const std::vector<MemoryRegion>& regions,
        const ScanValue& target,
        std::atomic<bool>& cancelFlag)
    {
        std::vector<ScanResult> results;
        const std::vector<uint8_t> pattern = target.toBytes();
        if (pattern.empty()) return results;

        size_t totalBytes = 0;
        for (const auto& r : regions)
            if (r.isScannable()) totalBytes += r.size;

        size_t doneBytes = 0;
        std::vector<uint8_t> buf(kChunkSize);

        for (const auto& region : regions) 
        {
            if (cancelFlag.load(std::memory_order_relaxed)) break;
            if (!region.isScannable()) continue;

            for (size_t offset = 0; offset < region.size; offset += kChunkSize) 
            {
                if (cancelFlag.load(std::memory_order_relaxed)) break;

                const size_t toRead = (std::min)(kChunkSize, region.size - offset);
                if (!mem.read(region.base + offset, buf.data(), toRead)) 
                {
                    doneBytes += toRead;
                    reportProgress(doneBytes, totalBytes, results.size());
                    continue;
                }

                forEachMatch(buf.data(), toRead, pattern, [&](size_t idx) 
                    {
                    std::vector<uint8_t> prev(buf.begin() + idx,
                    buf.begin() + idx + pattern.size());
                results.emplace_back(region.base + offset + idx, std::move(prev));
                    });

                doneBytes += toRead;
                reportProgress(doneBytes, totalBytes, results.size());
            }
        }

        return results;
    }

    std::vector<ScanResult> ExactValueScanner::nextScan(
        IProcessMemory& mem,
        const std::vector<ScanResult>& previous,
        const ScanValue& target,
        ScanCompare compare,
        std::atomic<bool>& cancelFlag)
    {
        std::vector<ScanResult> results;
        results.reserve(previous.size() / 2 + 1);

        const size_t sz = valueTypeSize(target.m_type);
        if (sz == 0) return results;

        const auto targetBytes = target.toBytes();
        const size_t total = previous.size();
        size_t done = 0;

        std::vector<uint8_t> cur(sz);

        for (const auto& r : previous) 
        {
            if (cancelFlag.load(std::memory_order_relaxed)) break;
            ++done;

            if (!mem.read(r.m_address, cur.data(), sz)) 
            {
                if ((done & 0x3FF) == 0)
                    reportProgress(done, total, results.size());
                continue;
            }

            if (compareBytes(cur, targetBytes, r.m_previousValue,
                target.m_type, compare)) 
            {
                ScanResult nr;
                nr.m_address = r.m_address;
                nr.m_previousValue = cur;
                nr.m_readable = true;
                results.push_back(std::move(nr));
            }

            if ((done & 0x3FF) == 0)
                reportProgress(done, total, results.size());
        }

        reportProgress(total, total, results.size());
        return results;
    }
}