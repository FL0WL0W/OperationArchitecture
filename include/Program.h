#pragma once

#include "Operations/Operation.h"

namespace OperationArchitecture
{
    // Each consecutive pair of bits describes one root, in source order.
    // A shared root has a single instruction address and a single lifetime.
    template<Interpreter *Owner>
    class Program
    {
        Operation<Owner> _first{};
        uint32_t _phases = 0;

    public:
        static constexpr uint32_t Startup = 1;
        static constexpr uint32_t Loop = 2;

        bool Load(const void *data, size_t bytes, uint32_t phases, OperationTable ids,
                  const OperationEntry *entries, size_t count, VariableMap *variables, uint32_t variableCount)
        {
            Clear();
            if (!phases) return false;
            Root roots[16]{};
            size_t n = 0;
            for (auto mask = phases; mask; mask >>= 2)
            {
                if (!(mask & 3)) return false;
                ++n;
            }
            if (!Owner->Load(data, bytes, ids, entries, count, roots, n, variables, variableCount))
                return false;

            _first.Address = roots[0].Address;
            _phases = phases;
            return true;
        }

        void Execute(uint32_t phase) const
        {
            auto op = _first;
            for (auto mask = _phases; mask; mask >>= 2)
            {
                if (mask & phase) op.Execute();
                op.Address = op.Address->Next();
            }
        }

        void Clear()
        {
            _first.Address = nullptr;
            _phases = 0;
            Owner->Clear();
        }
    };
}
