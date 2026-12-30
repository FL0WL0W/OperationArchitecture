#ifndef VARIABLEMAP_H
#define VARIABLEMAP_H

#include "Variable.h"
#include <memory>

namespace OperationArchitecture
{
    class VariableMap
    {
        friend class Interpreter;
        Variable *_variables = nullptr;
        uint32_t _count = 0;
        // Only standalone maps own their array. Keep the hot lookup fields first.
        std::unique_ptr<Variable[]> _owned;

        void Bind(Variable *variables, uint32_t count);

    public:
        void Initialize(uint32_t count);

        // IDs start at one. Pointers remain valid until Clear or Initialize.
        Variable* Get(uint32_t id)
        {
            if (id == 0 || id > _count)
                return nullptr;
            return GetUnchecked(id);
        }

        // Only for one-based IDs already validated against the current map.
        Variable* GetUnchecked(uint32_t id)
        {
            return &_variables[id - 1];
        }

        void Clear();
    };
}
#endif
