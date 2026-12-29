#pragma once

#include "Operations/Binding.h"
#include "Tables.h"

namespace OperationArchitecture
{
    struct Operation_LookupTableConfig
    {
        uint8_t XResolution;
        VariableType TableType;
        uint16_t Reserved;

        const float *XAxis() const { return reinterpret_cast<const float *>(this + 1); }
        template<class T> const T *Table() const
        {
            return reinterpret_cast<const T *>(reinterpret_cast<const uint8_t *>(this)
                + Tables::Offset(XResolution, TableType));
        }
        bool Valid(size_t bytes) const
        {
            return Tables::Valid(this, bytes, XResolution, XResolution, TableType)
                && Tables::SortedAxis(XAxis(), XResolution);
        }
    };

    struct Operation_LookupTable : ConfiguredOperation<Operation_LookupTableConfig>
    {
        Variable Execute(float x) const
        {
            const auto &c = Configuration();
            const auto index = Tables::Interpolate(x, c.XAxis(), c.XResolution);
            return Tables::Lookup(c, [&](const auto *table) {
                return Tables::InterpolateTable1(index, table);
            });
        }
    };
}
