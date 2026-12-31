#pragma once

#include "Operations/Binding.h"
#include "Tables.h"

namespace OperationArchitecture
{
    struct Operation_2AxisTableConfig
    {
        uint8_t XResolution;
        uint8_t YResolution;
        VariableType TableType;
        uint8_t Reserved;

        const float *XAxis() const { return Data<float>(this); }
        const float *YAxis() const { return Data<float>(this, XResolution * sizeof(float)); }
        template<class T> const T *Table() const
        {
            return Data<T>(this, (XResolution + YResolution) * sizeof(float));
        }

        bool Validate(size_t size) const
        {
            const auto x = XResolution;
            const auto y = YResolution;
            return Tables::Valid(this, size, x + y, x * y, TableType)
                && Tables::SortedAxis(XAxis(), x)
                && Tables::SortedAxis(YAxis(), y);
        }
    };

    struct Operation_2AxisTable
    {
        const Operation_2AxisTableConfig &_config;

        Variable Execute(float x, float y) const
        {
            const auto ix = Tables::Interpolate(x, _config.XAxis(), _config.XResolution);
            const auto iy = Tables::Interpolate(y, _config.YAxis(), _config.YResolution);
            return Tables::Lookup(_config, [&](const auto *table) {
                return Tables::InterpolateTable2(ix, _config.XResolution, iy, table);
            });
        }
    };
}
