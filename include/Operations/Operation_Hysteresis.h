#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"

namespace OperationArchitecture
{
    struct Operation_Hysteresis
    {
        static constexpr OperationSignature Signature{1, 3};

        void Execute(Variable **variables) const
        {
            // The bound output holds the previous state between calls.
            auto &output = *variables[0];
            const auto &value = *variables[1];
            const auto &lower = *variables[2];
            const auto &upper = *variables[3];

            // Explicit equality keeps an unordered sample from crossing either threshold.
            if (value > upper || value == upper)
                output = true;
            else if (value < lower || value == lower)
                output = false;
            else if (output.Type != BOOLEAN)
                output = static_cast<bool>(output);
        }
    };
}
