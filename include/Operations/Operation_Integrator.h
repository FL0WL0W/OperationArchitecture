#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"
#include <algorithm>
#include <cmath>

namespace OperationArchitecture
{
    struct Operation_Integrator
    {
        static constexpr OperationSignature Signature{1, 6};

        void Execute(Variable **variables) const
        {
            auto &output = *variables[0];
            const float input = *variables[1];
            const float gain = *variables[2];
            const float minimum = *variables[3];
            const float maximum = *variables[4];
            const float dt = *variables[5];
            const bool reset = *variables[6];
            if (!(minimum <= maximum)) return;

            float sum = reset ? 0.0f : static_cast<float>(output);
            if (!reset && dt > 0 && std::isfinite(dt) && std::isfinite(input) && std::isfinite(gain))
                sum += input * gain * dt;
            output = std::clamp(sum, minimum, maximum);
        }
    };
}
