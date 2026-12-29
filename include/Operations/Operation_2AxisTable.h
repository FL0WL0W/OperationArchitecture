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

        const float *XAxis() const { return reinterpret_cast<const float *>(this + 1); }
        const float *YAxis() const { return XAxis() + XResolution; }
        template<class T> const T *Table() const
        {
            return reinterpret_cast<const T *>(reinterpret_cast<const uint8_t *>(this)
                + Tables::Offset(XResolution + YResolution, TableType));
        }
        bool Valid(size_t bytes) const
        {
            return Tables::Valid(this, bytes, XResolution + YResolution, XResolution * YResolution, TableType)
                && Tables::SortedAxis(XAxis(), XResolution)
                && Tables::SortedAxis(YAxis(), YResolution);
        }
    };

    struct Operation_2AxisTable : ConfiguredOperation<Operation_2AxisTableConfig>
    {
        Variable Execute(float x, float y) const
        {
            const auto &c = Configuration();
            const auto ix = Tables::Interpolate(x, c.XAxis(), c.XResolution);
            const auto iy = Tables::Interpolate(y, c.YAxis(), c.YResolution);
            return Tables::Lookup(c, [&](const auto *table) {
                return Tables::InterpolateTable2(ix, c.XResolution, iy, table);
            });
        }
    };
}
