#pragma once

#include <atomic>
#include <functional>

#include "ScanResult.hpp"
#include "ScanValue.hpp"
#include "../defines.h"
#include "../platform/IProcessMemory.h"

namespace core
{
    class IScanner
    {
    public:
        virtual ~IScanner() = default;

        virtual std::vector<ScanResult> firstScan(
            IProcessMemory& mem,
            const std::vector<MemoryRegion>& regions,
            const ScanValue& target,
            std::atomic<bool>& cancelFlag) = 0;

        virtual std::vector<ScanResult> nextScan(
            IProcessMemory& mem,
            const std::vector<ScanResult>& previous,
            const ScanValue& target,
            ScanCompare compare,
            std::atomic<bool>& cancelFlag) = 0;

        using ProgressCb = std::function<void(size_t done, size_t total, size_t found)>;
        void setProgressCallback(ProgressCb cb) { m_progress = std::move(cb); }

    protected:
        ProgressCb m_progress;
        void reportProgress(size_t done, size_t total, size_t found)
        {
            if (m_progress) m_progress(done, total, found);
        }
    };
}