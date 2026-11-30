#pragma once

#include "IScanner.h"

namespace core 
{
    class ExactValueScanner final : public IScanner 
    {
    public:
        std::vector<ScanResult> firstScan(
            IProcessMemory& mem,
            const std::vector<MemoryRegion>& regions,
            const ScanValue& target,
            std::atomic<bool>& cancelFlag) override;

        std::vector<ScanResult> nextScan(
            IProcessMemory& mem,
            const std::vector<ScanResult>& previous,
            const ScanValue& target,
            ScanCompare compare,
            std::atomic<bool>& cancelFlag) override;

    private:
        static constexpr size_t kChunkSize = 64 * 1024; // 64 KiB
    };

}