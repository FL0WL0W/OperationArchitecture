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

    Variable* VariableMap::Get(uint32_t id)
    {
        if (id == 0 || id > _count)
            return nullptr;
        return &_variables[id - 1];
    }

    void VariableMap::Clear()
    {
        _count = 0;
        _variables.reset();
    }
}
