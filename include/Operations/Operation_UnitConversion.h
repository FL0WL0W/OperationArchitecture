#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_UnitConversionConfig
    {
        float Multiplier;
        float Adder;
    };

    struct Operation_UnitConversion : ConfiguredOperation<Operation_UnitConversionConfig>
    {
        Variable Execute(const Variable &x) const
        {
            return x * Variable(Configuration().Multiplier) + Variable(Configuration().Adder);
        }
    };
}
