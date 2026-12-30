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

        _owned.reset(new (std::nothrow) Variable[count]);
        _variables = _owned.get();
        if (_variables)
            _count = count;
    }

    void VariableMap::Bind(Variable *variables, uint32_t count)
    {
        Clear();
        _variables = variables;
        _count = count;
    }

    void VariableMap::Clear()
    {
        if (_owned) _owned.reset();
        else if (_variables) std::destroy_n(_variables, _count);
        _variables = nullptr;
        _count = 0;
    }
}
