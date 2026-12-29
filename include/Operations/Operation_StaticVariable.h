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
        const uint8_t *Value() const { return reinterpret_cast<const uint8_t *>(this + 1); }
        bool Valid(size_t bytes) const
        {
            if (bytes < 8) return false;
            if (Type == OTHER) return bytes == 12;
            if (Type == BIGOTHER)
            {
                const auto length = *reinterpret_cast<const uint32_t *>(Value());
                return length && length <= bytes - 8 && bytes - 8 - length < 4;
            }
            if (Type < UINT8 || Type > BOOLEAN) return false;
            if (Type == BOOLEAN && *Value() > 1) return false;
            return bytes == (VariableTypeSizeOf(Type) > 4 ? 12 : 8);
        }
    };

    struct Operation_StaticVariable : ConfiguredOperation<Operation_StaticVariableConfig>
    {
        Variable Execute() const
        {
            Variable value;
            const auto &c = Configuration();
            if (c.Type == BIGOTHER)
            {
                const auto length = *reinterpret_cast<const uint32_t *>(c.Value());
                if (auto *copy = std::malloc(length))
                {
                    std::memcpy(copy, c.Value() + 4, length);
                    value.POINTERValue = copy;
                    value.POINTERValueSize = length;
                    value.Type = BIGOTHER;
                }
                return value;
            }
            std::memcpy(value.ValueArray, c.Value(), c.Type == OTHER ? 8 : VariableTypeSizeOf(c.Type));
            value.Type = c.Type;
            if (value.Type == OTHER) value.ValueArray[VARIABLE_VALUE_SIZE - 1] = sizeof(uint64_t);
            return value;
        }
    };
}
