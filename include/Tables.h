#pragma once

#include "Variable.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace OperationArchitecture::Tables
{
    // The editor writes axes immediately after the four-byte prefix.
    // Table elements follow the axes at their natural alignment.
    inline size_t Offset(size_t axes, VariableType type)
    {
        const size_t alignment = VariableTypeAlignOf(type);
        return (4 + sizeof(float) * axes + alignment - 1) & ~(alignment - 1);
    }

    inline bool Valid(const void *data, size_t bytes, size_t axes, size_t cells, VariableType type)
    {
        if (!cells || type < UINT8 || type > BOOLEAN) return false;
        if (reinterpret_cast<uintptr_t>(data) % VariableTypeAlignOf(type)) return false;
        const size_t end = Offset(axes, type) + VariableTypeSizeOf(type) * cells;
        return ((end + 3) & ~size_t(3)) == bytes;
    }

    template<class C, class F> Variable Lookup(const C &c, F interpolate)
    {
        switch (c.TableType)
        {
        case UINT8: return interpolate(c.template Table<uint8_t>());
        case UINT16: return interpolate(c.template Table<uint16_t>());
        case UINT32: return interpolate(c.template Table<uint32_t>());
        case UINT64: return interpolate(c.template Table<uint64_t>());
        case INT8: return interpolate(c.template Table<int8_t>());
        case INT16: return interpolate(c.template Table<int16_t>());
        case INT32: return interpolate(c.template Table<int32_t>());
        case INT64: return interpolate(c.template Table<int64_t>());
        case FLOAT: return interpolate(c.template Table<float>());
        case DOUBLE: return interpolate(c.template Table<double>());
        case BOOLEAN: return interpolate(c.template Table<bool>());
        default: return {};
        }
    }

    struct InterpolationResponse
    {
        float Multiplier;
        uint8_t IndexL;
        uint8_t IndexH;
    };

    inline InterpolationResponse Interpolate(float value, const float *axis, uint8_t resolution)
    {
        if (resolution <= 1 || value <= axis[0])
            return {0, 0, 0};

        uint8_t high = 1;
        while (high < resolution && axis[high] < value)
            ++high;

        const uint8_t low = high - 1;
        if (high == resolution)
            return {0, low, low};

        return {(value - axis[low]) / (axis[high] - axis[low]), low, high};
    }

    template<class T, class Value>
    T InterpolatedValue(Value value)
    {
        if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>)
            return static_cast<T>(std::round(value));
        else
            return static_cast<T>(value);
    }

    template<class T>
    T InterpolateTable1(InterpolationResponse x, const T *table)
    {
        return InterpolatedValue<T>(table[x.IndexL] * (1 - x.Multiplier)
                                  + table[x.IndexH] * x.Multiplier);
    }

    template<class T>
    T InterpolateTable1(float value, const float *axis, uint8_t resolution, const T *table)
    {
        return InterpolateTable1(Interpolate(value, axis, resolution), table);
    }

    template<class T>
    T InterpolateTable2(InterpolationResponse x, uint8_t resolutionX, InterpolationResponse y, const T *table)
    {
        const auto *low = table + resolutionX * y.IndexL;
        const auto *high = table + resolutionX * y.IndexH;
        return InterpolatedValue<T>(
            low[x.IndexL] * (1 - x.Multiplier) * (1 - y.Multiplier)
          + low[x.IndexH] * x.Multiplier * (1 - y.Multiplier)
          + high[x.IndexL] * (1 - x.Multiplier) * y.Multiplier
          + high[x.IndexH] * x.Multiplier * y.Multiplier);
    }

    template<class T>
    T InterpolateTable2(float valueX, const float *axisX, uint8_t resolutionX,
                        float valueY, const float *axisY, uint8_t resolutionY, const T *table)
    {
        return InterpolateTable2(Interpolate(valueX, axisX, resolutionX), resolutionX,
                                 Interpolate(valueY, axisY, resolutionY), table);
    }
}
