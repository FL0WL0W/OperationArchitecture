#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_FaultDetectionConfig
    {
        float MinValue;
        float MaxValue;
        float DefaultValue;
    };

    struct Operation_FaultDetection : ConfiguredOperation<Operation_FaultDetectionConfig>
    {
        Variable Execute(const Variable &input) const
        {
            const auto &c = Configuration();
            const float value = input;
            if (!(value < c.MinValue || value > c.MaxValue)) return input;
            switch (input.Type)
            {
            case UINT8: return static_cast<uint8_t>(c.DefaultValue);
            case UINT16: return static_cast<uint16_t>(c.DefaultValue);
            case UINT32: return static_cast<uint32_t>(c.DefaultValue);
            case UINT64: return static_cast<uint64_t>(c.DefaultValue);
            case INT8: return static_cast<int8_t>(c.DefaultValue);
            case INT16: return static_cast<int16_t>(c.DefaultValue);
            case INT32: return static_cast<int32_t>(c.DefaultValue);
            case INT64: return static_cast<int64_t>(c.DefaultValue);
            case FLOAT: return c.DefaultValue;
            case DOUBLE: return static_cast<double>(c.DefaultValue);
            case BOOLEAN: return static_cast<bool>(c.DefaultValue);
            default: return {};
            }
        }
    };
}
