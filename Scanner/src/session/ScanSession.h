#pragma once

#include <vector>

#include "../scanner/ScanResult.hpp"
#include "../scanner/ScanValue.hpp"
#include "../defines.h"

namespace core 
{
class ScanSession 
{
public:
    ValueType type = ValueType::Int32;
    ScanCompare lastCompare = ScanCompare::Equal;
    std::vector<ScanResult> results;

    void clear() 
	{
        results.clear();
        type = ValueType::Int32;
        lastCompare = ScanCompare::Equal;
    }

    size_t count() const { return results.size(); }
};
}