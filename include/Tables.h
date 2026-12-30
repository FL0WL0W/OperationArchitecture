#pragma once

#include "Variable.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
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
        if (reinterpret_cast<uintptr_t>(data) % alignof(uint32_t)) return false;
        const size_t end = Offset(axes, type) + VariableTypeSizeOf(type) * cells;
        return ((end + 3) & ~size_t(3)) == bytes;
    }

    inline bool SortedAxis(const float *axis, uint8_t resolution)
    {
        for (size_t i = 1; i < resolution; ++i)
            if (!(axis[i - 1] <= axis[i])) return false;
        return true;
    }

    // A packed instruction can put an eight-byte cell on a four-byte boundary.
    // Copy only the cells selected by interpolation, keeping ordinary reads direct.
    template<class T> struct WideCell
    {
        uint32_t Words[2];
    };

    template<class T> T Read(const T &cell) { return cell; }

    template<class T> T Read(const WideCell<T> &cell)
    {
        static_assert(sizeof(T) == sizeof(cell));
        T value;
        std::memcpy(&value, cell.Words, sizeof(value));
        return value;
    }

    template<class C, class F> Variable Lookup(const C &c, F interpolate)
    {
        switch (c.TableType)
        {
        case UINT8: return interpolate(c.template Table<uint8_t>());
        case UINT16: return interpolate(c.template Table<uint16_t>());
        case UINT32: return interpolate(c.template Table<uint32_t>());
        case UINT64: return interpolate(c.template Table<WideCell<uint64_t>>());
        case INT8: return interpolate(c.template Table<int8_t>());
        case INT16: return interpolate(c.template Table<int16_t>());
        case INT32: return interpolate(c.template Table<int32_t>());
        case INT64: return interpolate(c.template Table<WideCell<int64_t>>());
        case FLOAT: return interpolate(c.template Table<float>());
        case DOUBLE: return interpolate(c.template Table<WideCell<double>>());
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
        if (resolution <= 1)
            return {0, 0, 0};

        uint8_t low = 0;
        uint8_t high = resolution - 1;
        float lower = axis[low];
        if (value <= lower) return {0, low, low};
        float upper = axis[high];
        if (value > upper) return {0, high, high};

        // Keep both endpoints so interpolation needs no further axis reads.
        while (high - low > 1)
        {
            const uint8_t mid = (low + high) / 2;
            const float point = axis[mid];
            if (point < value)
            {
                low = mid;
                lower = point;
            }
            else
            {
                high = mid;
                upper = point;
            }
        }

        return {(value - lower) / (upper - lower), low, high};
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
    auto InterpolateTable1(InterpolationResponse x, const T *table)
    {
        using Value = decltype(Read(table[0]));
        return InterpolatedValue<Value>(Read(table[x.IndexL]) * (1 - x.Multiplier)
                                      + Read(table[x.IndexH]) * x.Multiplier);
    }

    template<class T>
    auto InterpolateTable1(float value, const float *axis, uint8_t resolution, const T *table)
    {
        return InterpolateTable1(Interpolate(value, axis, resolution), table);
    }

    template<class T>
    auto InterpolateTable2(InterpolationResponse x, uint8_t resolutionX, InterpolationResponse y, const T *table)
    {
        const auto *low = table + resolutionX * y.IndexL;
        const auto *high = table + resolutionX * y.IndexH;
        return InterpolatedValue<decltype(Read(table[0]))>(
            Read(low[x.IndexL]) * (1 - x.Multiplier) * (1 - y.Multiplier)
          + Read(low[x.IndexH]) * x.Multiplier * (1 - y.Multiplier)
          + Read(high[x.IndexL]) * (1 - x.Multiplier) * y.Multiplier
          + Read(high[x.IndexH]) * x.Multiplier * y.Multiplier);
    }

    template<class T>
    auto InterpolateTable2(float valueX, const float *axisX, uint8_t resolutionX,
                        float valueY, const float *axisY, uint8_t resolutionY, const T *table)
    {
        return InterpolateTable2(Interpolate(valueX, axisX, resolutionX), resolutionX,
                                 Interpolate(valueY, axisY, resolutionY), table);
    }
}
