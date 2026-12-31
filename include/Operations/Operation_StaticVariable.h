#pragma once

#include "Operations/Binding.h"
#include <cstdlib>
#include <cstring>

namespace OperationArchitecture
{
    struct Operation_StaticVariableConfig
    {
        VariableType Type;
        uint8_t Reserved[3];
        size_t ValueOffset() const
        {
            if (Type == OTHER || Type == BIGOTHER) return sizeof(*this);
            return DataOffset(this, 0, VariableTypeAlignOf(Type));
        }
        const uint8_t *Value() const { return reinterpret_cast<const uint8_t *>(this) + ValueOffset(); }

        bool Validate(size_t size) const
        {
            if (size < 8) return false;
            if (Type == OTHER) return size == 12;
            if (Type == BIGOTHER)
            {
                const auto length = *reinterpret_cast<const uint32_t *>(Value());
                return length && length <= size - 8 && size - 8 - length < 4;
            }
            if (Type < UINT8 || Type > BOOLEAN) return false;
            if (Type == BOOLEAN && *Value() > 1) return false;
            const size_t end = ValueOffset() + VariableTypeSizeOf(Type);
            return size == ((end + 3) & ~size_t(3));
        }
    };

    struct Operation_StaticVariable
    {
        const Operation_StaticVariableConfig &_config;

        Variable Execute() const
        {
            Variable value;
            if (_config.Type == BIGOTHER)
            {
                const auto length = *reinterpret_cast<const uint32_t *>(_config.Value());
                if (auto *copy = std::malloc(length))
                {
                    std::memcpy(copy, _config.Value() + 4, length);
                    value.POINTERValue = copy;
                    value.POINTERValueSize = length;
                    value.Type = BIGOTHER;
                }
                return value;
            }
            std::memcpy(value.ValueArray, _config.Value(), _config.Type == OTHER ? 8 : VariableTypeSizeOf(_config.Type));
            value.Type = _config.Type;
            if (value.Type == OTHER) value.ValueArray[VARIABLE_VALUE_SIZE - 1] = sizeof(uint64_t);
            return value;
        }
    };
}
