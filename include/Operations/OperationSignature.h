#pragma once

#include <cstddef>
#include <cstdint>

namespace OperationArchitecture
{
    // Used only during validation. A condition prepends an input to its
    // child's frame, so returns need not start at index zero inside a tune.
    struct OperationSignature
    {
        uint8_t NumberOfReturnVariables;
        uint8_t NumberOfParameters;
        uint8_t FirstReturn;

        constexpr OperationSignature() : OperationSignature(0, 0) {}
        constexpr OperationSignature(size_t returns, size_t parameters, size_t firstReturn = 0)
            : NumberOfReturnVariables(255), NumberOfParameters(255), FirstReturn(0)
        {
            // Check before narrowing. The invalid pair can never fit in a frame.
            if (returns <= 255 && parameters <= 255 - returns && firstReturn <= parameters)
            {
                NumberOfReturnVariables = returns;
                NumberOfParameters = parameters;
                FirstReturn = returns ? firstReturn : 0;
            }
        }

        static constexpr OperationSignature Invalid() { return {255, 255}; }
        constexpr size_t VariableCount() const { return NumberOfReturnVariables + NumberOfParameters; }
        constexpr bool Valid() const { return VariableCount() <= 255; }

        constexpr bool IsReturn(size_t index) const
        {
            return index >= FirstReturn && index < FirstReturn + NumberOfReturnVariables;
        }

        constexpr bool operator==(OperationSignature other) const
        {
            return NumberOfReturnVariables == other.NumberOfReturnVariables &&
                   NumberOfParameters == other.NumberOfParameters && FirstReturn == other.FirstReturn;
        }
        constexpr bool operator!=(OperationSignature other) const { return !(*this == other); }

        // Group children reuse the same arguments from index zero.
        constexpr OperationSignature Merge(OperationSignature other) const
        {
            if (!Valid() || !other.Valid()) return Invalid();
            for (size_t i = 0; i < VariableCount() && i < other.VariableCount(); ++i)
                if (IsReturn(i) != other.IsReturn(i)) return Invalid();
            return VariableCount() >= other.VariableCount() ? *this : other;
        }
    };
}
