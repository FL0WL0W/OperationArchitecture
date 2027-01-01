#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"
#include <algorithm>
#include <cmath>

namespace OperationArchitecture
{
    struct Operation_SlewRate
    {
        static constexpr OperationSignature Signature{1, 4};

        void Execute(Variable **variables) const
        {
            auto &output = *variables[0];
            const float target = *variables[1];
            const float rise = *variables[2];
            const float fall = *variables[3];
            const float dt = *variables[4];
            if (!std::isfinite(target)) return;
            if (output.Type == VOID)
            {
                output = target;
                return;
            }
            if (!(dt > 0 && std::isfinite(dt) && rise >= 0 && fall >= 0)) return;
            const float previous = output;
            output = std::clamp(target, previous - fall * dt, previous + rise * dt);
        }
    };
}
