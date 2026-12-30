#include "VariableMap.h"
#include <new>

namespace OperationArchitecture
{
    void VariableMap::Initialize(uint32_t count)
    {
        // Release the previous variables before allocating its replacement.
        Clear();
        if (count == 0)
            return;

        _variables.reset(new (std::nothrow) Variable[count]);
        if (_variables)
            _count = count;
    }

    void VariableMap::Clear()
    {
        _count = 0;
        _variables.reset();
    }
}
