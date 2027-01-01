#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"
#include <cmath>

namespace OperationArchitecture
{
    struct Operation_Derivative
    {
        static constexpr OperationSignature Signature{1, 2};

        float _previous = NAN;

        void Execute(Variable **variables)
        {
            auto &output = *variables[0];
            const float input = *variables[1];
            const float dt = *variables[2];
            if (!std::isfinite(input))
            {
                _previous = NAN;
                output = 0.0f;
                return;
            }
            if (std::isnan(_previous))
                output = 0.0f;
            else if (dt > 0 && std::isfinite(dt))
                output = (input - _previous) / dt;
            else
                return;
            _previous = input;
        }
    };
}
