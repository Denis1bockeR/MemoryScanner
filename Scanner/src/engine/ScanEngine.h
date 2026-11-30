#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include "../defines.h"
#include "../scanner/ScanResult.hpp"
#include "../scanner/IScanner.h"
#include "../session/ScanSession.h"
#include "../regions/MemoryRegion.h"

namespace core 
{

    class IProcessMemory;

    class ScanEngine 
    {
    public:
        ScanEngine();
        ~ScanEngine();

        void setMemory(IProcessMemory* mem) { m_memory = mem; }
        IProcessMemory* memory() const { return m_memory; }

        using ProgressCb = std::function<void(int percent, size_t found)>;
        void setProgressCallback(ProgressCb cb) { m_progress = std::move(cb); }

        ScanSession startFirstScan(const ScanValue& target);

        ScanSession refine(const ScanSession& prev, ScanCompare compare, const ScanValue& target);

        void cancel() { m_cancel.store(true, std::memory_order_relaxed); }
        void resetCancel() { m_cancel.store(false, std::memory_order_relaxed); }

        enum class Mode { Exact, Fuzzy };
        void setMode(Mode m) { m_mode = m; }
        Mode mode() const { return m_mode; }

        std::vector<MemoryRegion> filterRegions(const std::vector<MemoryRegion>& raw) const;

    private:
        std::unique_ptr<IScanner> makeScanner() const;
        static int toPercent(size_t done, size_t total);

        IProcessMemory* m_memory = nullptr;
        Mode m_mode = Mode::Exact;
        std::atomic<bool> m_cancel{false};
        ProgressCb m_progress;
    };

}