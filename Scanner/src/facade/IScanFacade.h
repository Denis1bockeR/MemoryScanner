#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "../defines.h"
#include "../session/ScanSession.h"
#include "../platform/IProcessMemory.h"
#include "../platform/ProcessInfo.h"

namespace core 
{
    class IScanFacade 
    {
    public:
        virtual ~IScanFacade() = default;

        virtual std::vector<ProcessInfo> listProcesses() = 0;
        virtual bool attach(uint32_t pid) = 0;
        virtual void detach() = 0;
        virtual bool isAttached() const = 0;

        virtual ScanSession startFirstScan(ValueType type, const ScanValue& value) = 0;
        virtual ScanSession refineScan(ScanCompare compare, const ScanValue& value) = 0;
        virtual void cancelScan() = 0;

        virtual bool writeValue(uintptr_t address, ValueType type, const ScanValue& value) = 0;

        using ProgressCallback = std::function<void(int percent, size_t found)>;
        virtual void setProgressCallback(ProgressCallback cb) = 0;
    };
