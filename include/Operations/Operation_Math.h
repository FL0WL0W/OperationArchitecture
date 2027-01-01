#pragma once

#include "Variable.h"
#include <cmath>
#include <limits>

namespace OperationArchitecture
{
    struct Operation_Select
    {
        Variable Execute(bool condition, const Variable &whenTrue, const Variable &whenFalse) const
        {
            return condition ? whenTrue : whenFalse;
        }
    };

    struct Operation_IsFinite
    {
        bool Execute(const Variable &value) const
        {
            switch (value.Type)
            {
            case FLOAT: return std::isfinite(value.FLOATValue);
            case DOUBLE: return std::isfinite(value.DOUBLEValue);
            case BOOLEAN: return true;
            default: return value.Type >= UINT8 && value.Type <= INT64;
            }
        }
    };

    struct Operation_Absolute
    {
        template<class T>
        static Variable Magnitude(T value)
        {
            // Only the most negative value needs the unsigned type of the same width.
            if (value == std::numeric_limits<T>::min())
                return static_cast<std::make_unsigned_t<T>>(value);
            return static_cast<T>(value < 0 ? -value : value);
        }

        Variable Execute(const Variable &value) const
        {
            switch (value.Type)
            {
            case INT8: return Magnitude(value.INT8Value);
            case INT16: return Magnitude(value.INT16Value);
            case INT32: return Magnitude(value.INT32Value);
            case INT64: return Magnitude(value.INT64Value);
            case FLOAT: return std::fabs(value.FLOATValue);
            case DOUBLE: return std::fabs(value.DOUBLEValue);
            case UINT8:
            case UINT16:
            case UINT32:
            case UINT64:
            case BOOLEAN: return value;
            default: return {};
            }
        }
    };

    inline bool IsNaN(const Variable &value)
    {
        return (value.Type == FLOAT && std::isnan(value.FLOATValue)) ||
               (value.Type == DOUBLE && std::isnan(value.DOUBLEValue));
    }

    // Variable relational operators leave booleans unordered. For limits
    // treat a boolean as zero or one without changing the selected type.
    inline bool Below(const Variable &left, const Variable &right)
    {
        if (left.Type == BOOLEAN || right.Type == BOOLEAN)
        {
            if (left.Type == DOUBLE || right.Type == DOUBLE)
                return static_cast<double>(left) < static_cast<double>(right);
            return static_cast<float>(left) < static_cast<float>(right);
        }
        return left < right;
    }

    struct Operation_Minimum
    {
        Variable Execute(const Variable &left, const Variable &right) const
        {
            return Below(right, left) || IsNaN(right) ? right : left;
        }
    };

    struct Operation_Maximum
    {
        Variable Execute(const Variable &left, const Variable &right) const
        {
            return Below(left, right) || IsNaN(right) ? right : left;
        }
    };

    struct Operation_Clamp
    {
        Variable Execute(const Variable &input, const Variable &minimum, const Variable &maximum) const
        {
            if (Below(maximum, minimum) || IsNaN(minimum) || IsNaN(maximum)) return NAN;
            if (Below(input, minimum)) return minimum;
            if (Below(maximum, input)) return maximum;
            return input;
        }
    };

    struct Operation_Add
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left + right; }
    };

    struct Operation_Subtract
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left - right; }
    };

    struct Operation_Multiply
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left * right; }
    };

    struct Operation_Divide
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left / right; }
    };

    struct Operation_SquareRoot
    {
        Variable Execute(const Variable &value) const
        {
            switch (value.Type)
            {
            case UINT8:
            case INT8:
            case UINT16:
            case INT16:
            case UINT32:
            case INT32:
            case FLOAT:
                return std::sqrt(static_cast<float>(value));
            case UINT64:
            case INT64:
            case DOUBLE:
            case BOOLEAN:
                return std::sqrt(static_cast<double>(value));
            default:
                return {};
            }
        }
    };

    struct Operation_And
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left & right; }
    };

    struct Operation_Or
    {
        Variable Execute(const Variable &left, const Variable &right) const { return left | right; }
    };

    struct Operation_GreaterThan
    {
        bool Execute(const Variable &left, const Variable &right) const { return left > right; }
    };

    struct Operation_LessThan
    {
        bool Execute(const Variable &left, const Variable &right) const { return left < right; }
    };

    struct Operation_Equal
    {
        bool Execute(const Variable &left, const Variable &right) const { return left == right; }
    };

    struct Operation_GreaterThanOrEqual
    {
        bool Execute(const Variable &left, const Variable &right) const { return left >= right; }
    };

    struct Operation_LessThanOrEqual
    {
        bool Execute(const Variable &left, const Variable &right) const { return left <= right; }
    };

    struct Operation_NotEqual
    {
        bool Execute(const Variable &left, const Variable &right) const { return left != right; }
    };

    struct Operation_Not
    {
        bool Execute(const Variable &value) const
        {
            switch (value.Type)
            {
            case UINT8: return !static_cast<uint8_t>(value);
            case UINT16: return !static_cast<uint16_t>(value);
            case UINT32: return !static_cast<uint32_t>(value);
            case UINT64: return !static_cast<uint64_t>(value);
            case INT8: return !static_cast<int8_t>(value);
            case INT16: return !static_cast<int16_t>(value);
            case INT32: return !static_cast<int32_t>(value);
            case INT64: return !static_cast<int64_t>(value);
            case FLOAT: return !static_cast<float>(value);
            case DOUBLE: return !static_cast<double>(value);
            case BOOLEAN: return !static_cast<bool>(value);
            default: return false;
            }
        }
    };
}
