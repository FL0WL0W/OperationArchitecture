#pragma once

#include "Operations/Binding.h"
#include <cmath>

namespace OperationArchitecture
{
    struct Operation_WeightedDerivativeConfig
    {
        uint16_t SampleCount;
        uint16_t PointCount;

        const float *TimeAxis() const { return Data<float>(this); }
        const float *Weights() const { return TimeAxis() + PointCount; }

        bool Validate(size_t size) const
        {
            if (!SampleCount || !PointCount || size != sizeof(*this) + 2 * PointCount * sizeof(float)) return false;
            const float *times = TimeAxis();
            const float *weights = Weights();
            float total = 0;
            for (uint16_t i = 0; i < PointCount; ++i)
            {
                if (!std::isfinite(times[i]) || times[i] < 0 || (i && times[i] <= times[i - 1])) return false;
                if (weights[i] < 0) return false;
                total += weights[i];
            }
            return total > 0 && std::isfinite(total);
        }
    };

    struct Operation_WeightedDerivative
    {
        static constexpr OperationSignature Signature{1, 2};

        struct Sample
        {
            float Value;
            float DeltaTime;
        };

        const Operation_WeightedDerivativeConfig &_config;
        Sample *_history;
        uint16_t _next = 0;
        uint16_t _count = 0;

        Operation_WeightedDerivative(const Operation_WeightedDerivativeConfig &config, Sample *history)
            : _config(config), _history(history) {}

        static void *Create(StateArena &arena, const void *data)
        {
            const auto &config = *static_cast<const Operation_WeightedDerivativeConfig *>(data);
            auto *history = arena.Array<Sample>(config.SampleCount);
            return arena.Create<Operation_WeightedDerivative>(config, history);
        }

        void Execute(Variable **variables)
        {
            auto &output = *variables[0];
            const float input = *variables[1];
            const float dt = *variables[2];
            if (!std::isfinite(input))
            {
                _count = 0;
                output = 0.0f;
                return;
            }
            if (_count && !(dt > 0 && std::isfinite(dt))) return;

            const auto capacity = _config.SampleCount;
            const auto points = _config.PointCount;
            const float *times = _config.TimeAxis();
            const float *weights = _config.Weights();
            uint16_t upper = 0;
            float elapsed = dt;
            float sum = 0;
            float total = 0;
            auto index = _next;
            for (uint16_t i = 0; i < _count; ++i)
            {
                if (!index) index = capacity;
                const auto &sample = _history[--index];
                // Age only increases, so each curve segment is visited once.
                while (upper < points && elapsed > times[upper]) ++upper;
                float weight;
                if (upper == points)
                {
                    weight = weights[points - 1];
                    if (weight == 0) break;
                }
                else if (!upper)
                    weight = weights[0];
                else
                {
                    const float start = times[upper - 1];
                    const float fraction = (elapsed - start) / (times[upper] - start);
                    weight = weights[upper - 1] * (1 - fraction) + weights[upper] * fraction;
                }
                if (weight > 0)
                {
                    sum += weight * ((input - sample.Value) / elapsed);
                    total += weight;
                }
                // Each stored interval leads from this sample back to the next older one.
                elapsed += sample.DeltaTime;
            }
            output = total > 0 ? sum / total : 0.0f;
            _history[_next] = {input, dt};
            if (++_next == capacity) _next = 0;
            if (_count < capacity) ++_count;
        }
    };
}
