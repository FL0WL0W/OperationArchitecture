#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_PolynomialConfig
    {
        float MinValue;
        float MaxValue;
        uint8_t Count;
        uint8_t Reserved[3];

        const float *Coefficients() const { return reinterpret_cast<const float *>(this + 1); }
        bool Valid(size_t bytes) const
        {
            return Count && bytes - sizeof(*this) == Count * sizeof(float);
        }
    };

    struct Operation_Polynomial : ConfiguredOperation<Operation_PolynomialConfig>
    {
        float Execute(float x) const
        {
            const auto &c = Configuration();
            const auto *a = c.Coefficients();
            // Horner's method, starting with the highest power.
            float value = a[c.Count - 1];
            for (unsigned i = c.Count - 1; i > 0; --i)
                value = value * x + a[i - 1];
            if (value < c.MinValue) return c.MinValue;
            if (value > c.MaxValue) return c.MaxValue;
            return value;
        }
    };
}
