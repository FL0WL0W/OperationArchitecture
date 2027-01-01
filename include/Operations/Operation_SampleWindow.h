#pragma once

#include "Operations/Binding.h"
#include <cmath>

namespace OperationArchitecture
{
    template<uint16_t Minimum>
    struct SampleWindowConfig
    {
        uint16_t SampleCount;

        bool Validate() const { return SampleCount >= Minimum; }
    };

    // One ring per instruction. The statistic sees the newest sample at index,
    // and the displaced sample is zero while the window is filling.
    template<class Statistic, uint16_t Minimum = 1>
    struct Operation_SampleWindow
    {
        using Config = SampleWindowConfig<Minimum>;
        const Config &_config;
        float *_samples;
        uint16_t _next = 0;
        uint16_t _count = 0;
        [[no_unique_address]] Statistic _statistic{};

        Operation_SampleWindow(const Config &config, float *samples)
            : _config(config), _samples(samples) {}

        static void *Create(StateArena &arena, const void *data)
        {
            const auto &config = *static_cast<const Config *>(data);
            auto *samples = arena.Array<float>(config.SampleCount);
            return arena.Create<Operation_SampleWindow>(config, samples);
        }

        auto Execute(float input)
        {
            if (!std::isfinite(input))
            {
                _next = _count = 0;
                _statistic = {};
                return Statistic::Invalid();
            }

            const auto capacity = _config.SampleCount;
            const auto index = _next;
            const float removed = _count == capacity ? _samples[index] : 0.f;
            _samples[index] = input;
            if (_count < capacity) ++_count;
            if (++_next == capacity) _next = 0;
            return _statistic.Update(_samples, _count, index, removed);
        }
    };

    struct MovingAverage
    {
        float _sum = 0;
        float _block = 0;

        static float Invalid() { return NAN; }
        float Update(const float *samples, uint16_t count, uint16_t index, float removed)
        {
            // Rebase once per pass through the ring to bound rounding drift.
            if (index == 0) _block = 0;
            _block += samples[index];
            if (index + 1 == count) _sum = _block;
            else _sum = (_sum - removed) + samples[index];
            return _sum / count;
        }
    };

    template<bool Maximum>
    struct MovingExtremum
    {
        uint16_t _best = 0;

        static float Invalid() { return NAN; }
        float Update(const float *samples, uint16_t count, uint16_t index, float)
        {
            const auto better = [&](uint16_t i) {
                return Maximum ? samples[i] >= samples[_best] : samples[i] <= samples[_best];
            };
            if (_best == index)
            {
                for (uint16_t i = 0; i < count; ++i)
                    if (better(i)) _best = i;
            }
            else if (better(index)) _best = index;
            return samples[_best];
        }
    };

    struct MaximumDelta
    {
        using Result = std::tuple<float, float>;
        static Result Invalid() { return {NAN, NAN}; }
        Result Update(const float *samples, uint16_t count, uint16_t index, float)
        {
            float from = samples[index];
            float to = from;
            float newer = to;
            // Walk newest first so ties favor the latest adjacent pair.
            for (uint16_t i = 1; i < count; ++i)
            {
                if (!index) index = count;
                const float older = samples[--index];
                if (i == 1 || newer - older > to - from)
                {
                    from = older;
                    to = newer;
                }
                newer = older;
            }
            return {from, to};
        }
    };

    using Operation_MovingAverage = Operation_SampleWindow<MovingAverage>;
    using Operation_MovingMinimum = Operation_SampleWindow<MovingExtremum<false>>;
    using Operation_MovingMaximum = Operation_SampleWindow<MovingExtremum<true>>;
    using Operation_MaximumDelta = Operation_SampleWindow<MaximumDelta, 2>;
}
