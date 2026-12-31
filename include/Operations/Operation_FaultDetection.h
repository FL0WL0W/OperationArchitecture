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

    struct Operation_FaultDetection
    {
        const Operation_FaultDetectionConfig &_config;

        Variable Execute(const Variable &input) const
        {
            const float value = input;
            if (!(value < _config.MinValue || value > _config.MaxValue)) return input;
            switch (input.Type)
            {
            case UINT8: return static_cast<uint8_t>(_config.DefaultValue);
            case UINT16: return static_cast<uint16_t>(_config.DefaultValue);
            case UINT32: return static_cast<uint32_t>(_config.DefaultValue);
            case UINT64: return static_cast<uint64_t>(_config.DefaultValue);
            case INT8: return static_cast<int8_t>(_config.DefaultValue);
            case INT16: return static_cast<int16_t>(_config.DefaultValue);
            case INT32: return static_cast<int32_t>(_config.DefaultValue);
            case INT64: return static_cast<int64_t>(_config.DefaultValue);
            case FLOAT: return _config.DefaultValue;
            case DOUBLE: return static_cast<double>(_config.DefaultValue);
            case BOOLEAN: return static_cast<bool>(_config.DefaultValue);
            default: return {};
            }
        }
    };
}
