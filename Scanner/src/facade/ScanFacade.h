#pragma once

#include <memory>

#include "IScanFacade.h"
#include "../engine/ScanEngine.h"
#include "../platform/IProcessEnumerator.h"

namespace core 
{
    class ScanFacade : public IScanFacade 
    {
    public:
        ScanFacade();
        ~ScanFacade() override = default;

        std::vector<ProcessInfo> listProcesses() override;
        bool attach(uint32_t pid) override;
        void detach() override;
        bool isAttached() const override;

        ScanSession startFirstScan(ValueType type, const ScanValue& value) override;
        ScanSession refineScan(ScanCompare compare, const ScanValue& value) override;
        void cancelScan() override;

        bool writeValue(uintptr_t address, ValueType type, const ScanValue& value) override;

        void setProgressCallback(ProgressCallback cb) override;

    private:
        std::unique_ptr<IProcessEnumerator> m_enumerator;
        std::unique_ptr<IProcessMemory>     m_memory;
        ScanEngine                          m_engine;
        ProgressCallback                    m_progress;
        uint32_t                            m_attachedPid = 0;

        ScanSession m_session;
    };
}