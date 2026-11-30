#include "ScanEngine.h"
#include "../platform/IProcessMemory.h"
#include "../scanner/ExactValueScanner.h"
#include "../scanner/FuzzyScanner.h"

namespace core 
{
    std::unique_ptr<IScanner> ScanEngine::makeScanner() const 
    {
        if (m_mode == Mode::Fuzzy)
            return std::make_unique<FuzzyScanner>();
        return std::make_unique<ExactValueScanner>();
    }

    int ScanEngine::toPercent(size_t done, size_t total) 
    {
        if (total == 0) return 0;
        if (done >= total) return 100;
        return static_cast<int>((done * 100ull) / total);
    }

    std::vector<MemoryRegion> ScanEngine::filterRegions(const std::vector<MemoryRegion>& raw) const
    {
        std::vector<MemoryRegion> out;
        out.reserve(raw.size());
        for (const auto& r : raw) {
            if (r.empty() || !r.readable) continue;
            if (r.size > (1ull << 30)) continue;   // > 1 GiB
            out.push_back(r);
        }
        return out;
    }

    ScanSession ScanEngine::startFirstScan(const ScanValue& target) 
    {
        ScanSession session;
        session.type = target.m_type;
        if (!m_memory) return session;

        resetCancel();
        auto regions = filterRegions(m_memory->queryRegions());

        auto scanner = makeScanner();
        scanner->setProgressCallback([this](size_t d, size_t t, size_t f) 
        {
        if (m_progress) m_progress(toPercent(d, t), f);
        });

        session.results = scanner->firstScan(*m_memory, regions, target, m_cancel);
        session.lastCompare = ScanCompare::Equal;

        if (m_progress) m_progress(100, session.results.size());
        return session;
    }

    ScanSession ScanEngine::refine(const ScanSession& prev, ScanCompare compare, const ScanValue& target)
    {
        ScanSession session;
        session.type = target.m_type;
        session.lastCompare = compare;
        if (!m_memory || prev.results.empty()) return session;

        resetCancel();
        auto scanner = makeScanner();
        scanner->setProgressCallback([this](size_t d, size_t t, size_t f) 
        {
            if (m_progress) m_progress(toPercent(d, t), f);
        });

        session.results = scanner->nextScan(
            *m_memory, prev.results, target, compare, m_cancel);

        if (m_progress) m_progress(100, session.results.size());
        return session;
    }
}