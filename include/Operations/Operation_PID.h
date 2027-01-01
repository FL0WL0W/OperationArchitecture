#pragma once

#include <algorithm>

namespace OperationArchitecture
{
    struct Operation_PID
    {
        float Execute(float proportional, float integral, float derivative,
                      float kp, float ki, float kd, float minimum, float maximum) const
        {
            if (!(minimum <= maximum)) return 0.0f;
            return std::clamp(kp * proportional + ki * integral + kd * derivative, minimum, maximum);
        }
    };
}
