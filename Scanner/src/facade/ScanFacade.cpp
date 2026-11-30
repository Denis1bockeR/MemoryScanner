#include <algorithm>

#include "ScanFacade.h"
#include "../platform/ProcessEnumerator.h"
#include "../platform/ProcessMemory.h"

namespace core {

    ScanFacade::ScanFacade()
        : m_enumerator(IProcessEnumerator::create())
        , m_memory(IProcessMemory::create())
    {
        m_engine.setProgressCallback([this](int p, size_t f) 
            {
            if (m_progress) m_progress(p, f);
            });
    }

    std::vector<ProcessInfo> ScanFacade::listProcesses() 
    {
        return m_enumerator->list();
    }

    bool ScanFacade::attach(uint32_t pid) 
    {
        if (!m_memory->attach(pid)) return false;
        m_engine.setMemory(m_memory.get());
        m_attachedPid = pid;
        return true;
    }

    void ScanFacade::detach() 
    {
        m_engine.setMemory(nullptr);
        m_memory->detach();
        m_attachedPid = 0;
    }

    bool ScanFacade::isAttached() const 
    {
        return m_memory && m_memory->isAttached();
    }

    ScanSession ScanFacade::startFirstScan(ValueType type, const ScanValue& value) 
    {
        m_engine.setMode(ScanEngine::Mode::Exact);
        return m_engine.startFirstScan(value);
    }

    ScanSession ScanFacade::refineScan(ScanCompare compare, const ScanValue& value) 
    {
        static ScanSession s_prev;
        s_prev = m_engine.refine(s_prev, compare, value);
        return s_prev;
    }

    void ScanFacade::cancelScan() 
    {
        m_engine.cancel();
    }

    bool ScanFacade::writeValue(uintptr_t address, ValueType type, const ScanValue& value) 
    {
        auto bytes = value.toBytes();
        return m_memory->write(address, bytes.data(), bytes.size());
    }

    void ScanFacade::setProgressCallback(ProgressCallback cb) 
    {
        m_progress = std::move(cb);
    }

}