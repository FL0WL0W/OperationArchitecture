#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_UnitConversionConfig
    {
        float Multiplier;
        float Adder;
    };

    struct Operation_UnitConversion
    {
        const Operation_UnitConversionConfig &_config;

        Variable Execute(const Variable &x) const
        {
            return x * Variable(_config.Multiplier) + Variable(_config.Adder);
        }
    };
}
