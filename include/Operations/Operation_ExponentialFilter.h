#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"
#include <cmath>

namespace OperationArchitecture
{
    struct Operation_ExponentialFilter
    {
        static constexpr OperationSignature Signature{1, 3};

        void Execute(Variable **variables) const
        {
            auto &output = *variables[0];
            const float input = *variables[1];
            const float timeConstant = *variables[2];
            const float dt = *variables[3];
            if (!std::isfinite(input)) return;
            if (output.Type != VOID && !(dt > 0 && std::isfinite(dt) && timeConstant >= 0)) return;
            if (output.Type == VOID || timeConstant == 0)
            {
                output = input;
                return;
            }
            const float previous = output;
            const float alpha = dt / (timeConstant + dt);
            output = previous + alpha * (input - previous);
        }
    };
}
