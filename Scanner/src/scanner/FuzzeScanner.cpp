#include <algorithm>
#include <cstring>

#include "FuzzyScanner.h"
#include "../platform/IProcessMemory.h"

namespace core 
{
    namespace 
    {
        bool fuzzyCompare(const std::vector<uint8_t>& current,
            const std::vector<uint8_t>& previous,
            ValueType type,
            ScanCompare cmp)
        {
            if (cmp == ScanCompare::Unknown) return true;
            if (current.size() != previous.size() || current.empty())
                return false;

            if (type == ValueType::Float) 
            {
                if (current.size() != sizeof(float)) return false;
                float c, p;
                std::memcpy(&c, current.data(), sizeof(c));
                std::memcpy(&p, previous.data(), sizeof(p));
                switch (cmp) 
                {
                case ScanCompare::Changed:   return c != p;
                case ScanCompare::Unchanged: return c == p;
                case ScanCompare::Increased: return c > p;
                case ScanCompare::Decreased: return c < p;
                default: return false;
                }
            }

            if (type == ValueType::Double) 
            {
                if (current.size() != sizeof(double)) return false;
                double c, p;
                std::memcpy(&c, current.data(), sizeof(c));
                std::memcpy(&p, previous.data(), sizeof(p));
                switch (cmp) 
                {
                case ScanCompare::Changed:   return c != p;
                case ScanCompare::Unchanged: return c == p;
                case ScanCompare::Increased: return c > p;
                case ScanCompare::Decreased: return c < p;
                default: return false;
                }
            }

            int64_t c = 0, p = 0;
            std::memcpy(&c, current.data(), (std::min)(current.size(), sizeof(c)));
            std::memcpy(&p, previous.data(), (std::min)(previous.size(), sizeof(p)));
            switch (cmp) 
            {
            case ScanCompare::Changed:   return c != p;
            case ScanCompare::Unchanged: return c == p;
            case ScanCompare::Increased: return c > p;
            case ScanCompare::Decreased: return c < p;
            default: return false;
            }
        }

    }

    std::vector<ScanResult> FuzzyScanner::firstScan(
        IProcessMemory& mem,
        const std::vector<MemoryRegion>& regions,
        const ScanValue& target,
        std::atomic<bool>& cancelFlag)
    {
        std::vector<ScanResult> results;

        const size_t sz = valueTypeSize(target.m_type);
        if (sz == 0) return results;

        const bool hasTarget = !std::holds_alternative<std::monostate>(target.m_payload);
        const std::vector<uint8_t> targetBytes = hasTarget ? target.toBytes()
            : std::vector<uint8_t>{};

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

                for (size_t i = 0; i + sz <= toRead; i += sz) 
                {
                    if (hasTarget &&
                        std::memcmp(buf.data() + i, targetBytes.data(), sz) != 0)
                        continue;

                    std::vector<uint8_t> prev(buf.begin() + i, buf.begin() + i + sz);
                    results.emplace_back(region.base + offset + i, std::move(prev));
                }

                doneBytes += toRead;
                reportProgress(doneBytes, totalBytes, results.size());
            }
        }

        return results;
    }

    std::vector<ScanResult> FuzzyScanner::nextScan(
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

        const size_t total = previous.size();
        size_t done = 0;
        std::vector<uint8_t> cur(sz);

        for (const auto& r : previous) {
            if (cancelFlag.load(std::memory_order_relaxed)) break;
            ++done;

            if (!mem.read(r.m_address, cur.data(), sz)) 
            {
                if ((done & 0x3FF) == 0)
                    reportProgress(done, total, results.size());
                continue;
            }

            if (fuzzyCompare(cur, r.m_previousValue, target.m_type, compare)) 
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