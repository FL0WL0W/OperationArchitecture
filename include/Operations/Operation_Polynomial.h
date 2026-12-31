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

        const float *Coefficients() const { return Data<float>(this); }

        bool Validate(size_t size) const
        {
            return Count && size - sizeof(*this) == Count * sizeof(float);
        }
    };

    struct Operation_Polynomial
    {
        const Operation_PolynomialConfig &_config;

        float Execute(float x) const
        {
            const auto *a = _config.Coefficients();
            // Horner's method, starting with the highest power.
            float value = a[_config.Count - 1];
            for (unsigned i = _config.Count - 1; i > 0; --i)
                value = value * x + a[i - 1];
            if (value < _config.MinValue) return _config.MinValue;
            if (value > _config.MaxValue) return _config.MaxValue;
            return value;
        }
    };
}
