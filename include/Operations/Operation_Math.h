#pragma once

#include "Variable.h"
#include <cmath>

namespace OperationArchitecture
{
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
