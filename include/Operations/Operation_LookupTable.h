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

        const float *XAxis() const { return Data<float>(this); }
        template<class T> const T *Table() const
        {
            return Data<T>(this, XResolution * sizeof(float));
        }

        bool Validate(size_t size) const
        {
            return Tables::Valid(this, size, XResolution, XResolution, TableType)
                && Tables::SortedAxis(XAxis(), XResolution);
        }
    };

    struct Operation_LookupTable
    {
        const Operation_LookupTableConfig &_config;

        Variable Execute(float x) const
        {
            const auto index = Tables::Interpolate(x, _config.XAxis(), _config.XResolution);
            return Tables::Lookup(_config, [&](const auto *table) {
                return Tables::InterpolateTable1(index, table);
            });
        }
    };
}
