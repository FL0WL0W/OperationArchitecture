#include "gtest/gtest.h"
#include "InstructionImage.h"

using namespace OperationArchitecture;

namespace
{
    Interpreter interpreter;
    VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;

    class WeightedDerivativeTests : public testing::Test
    {
    protected:
        InstructionImage image;
        Root root{{1, 2}};
        Variable rate;

        bool Load(uint16_t samples, std::initializer_list<float> times, std::initializer_list<float> weights)
        {
            interpreter.Clear();
            image = {};
            const auto start = image.open(10031);
            image.append(Operation_WeightedDerivativeConfig{samples, static_cast<uint16_t>(times.size())});
            for (float time : times) image.append(time);
            for (float weight : weights) image.append(weight);
            image.close(start);
            return interpreter.Load(image.words.data(), image.bytes(), image.operations(),
                entries.data(), entries.size(), &root, 1);
        }

        float Sample(Variable input, Variable dt)
        {
            Variable *args[]{&rate, &input, &dt};
            Operation<&interpreter>{root.Address}.Execute(args);
            return float(rate);
        }

        void TearDown() override { interpreter.Clear(); }
    };

    TEST_F(WeightedDerivativeTests, InterpolatesWeightsByCumulativeSampleAge)
    {
        ASSERT_TRUE(Load(8, {0, 2, 6}, {1, 3, 1}));
        EXPECT_FLOAT_EQ(0, Sample(0, 0));
        EXPECT_FLOAT_EQ(2, Sample(6, 3));
        Sample(11, 2);
        // Ages 1, 3 and 6 give weights 2, 2.5 and 1 for slopes 1, 2 and 2.
        EXPECT_FLOAT_EQ(18.0f / 11, Sample(12, 1));
    }

    TEST_F(WeightedDerivativeTests, HistoryCapacityIsIndependentOfCurveSize)
    {
        ASSERT_TRUE(Load(4, {0, 4}, {0, 4}));
        const auto bytes = interpreter.StateBytes();
        Sample(0, 0);
        for (int i = 0; i < 3; ++i) Sample(100, 1);
        EXPECT_FLOAT_EQ(10, Sample(100, 1));
        EXPECT_FLOAT_EQ(0, Sample(100, 1));
        ASSERT_TRUE(Load(16, {0, 4}, {0, 4}));
        EXPECT_EQ(bytes + 12 * sizeof(Operation_WeightedDerivative::Sample), interpreter.StateBytes());
    }

    TEST_F(WeightedDerivativeTests, ClampsOutsideTheCurveAndHonorsAZeroTail)
    {
        ASSERT_TRUE(Load(6, {1, 2}, {1, 3}));
        Sample(0, 0);
        Sample(4, 2.5f);
        EXPECT_FLOAT_EQ(2.5f, Sample(6, 0.5f));
        ASSERT_TRUE(Load(6, {0, 1, 2}, {0, 1, 0}));
        Sample(0, 0);
        EXPECT_FLOAT_EQ(0, Sample(100, 3));
        EXPECT_FLOAT_EQ(2, Sample(102, 1));
        EXPECT_FLOAT_EQ(0, Sample(102, 1));
    }

    TEST_F(WeightedDerivativeTests, ConstantInputHasZeroSlopeAtUnevenIntervals)
    {
        ASSERT_TRUE(Load(8, {0, 0.005f, 0.01f}, {1, 2, 3}));
        for (float dt : {0.0f, 0.001f, 0.002f, 0.004f, 0.001f, 0.007f})
            EXPECT_FLOAT_EQ(0, Sample(10, dt));
    }

    TEST_F(WeightedDerivativeTests, UnevenRampPreservesSlopeAcrossHistoryWraps)
    {
        ASSERT_TRUE(Load(12, {0, 0.05f, 0.1f}, {0.5f, 1, 2}));
        float value = 100;
        EXPECT_FLOAT_EQ(0, Sample(value, 0));
        for (unsigned i = 0; i < 50; ++i)
        {
            const float dt = (1 + i % 5) / 128.0f;
            value -= 10 * dt;
            EXPECT_FLOAT_EQ(-10, Sample(value, dt));
        }
    }

    TEST_F(WeightedDerivativeTests, TwoIntervalWindowRejectsAlternatingNoise)
    {
        ASSERT_TRUE(Load(2, {0.01f, 0.02f}, {0, 1}));
        EXPECT_FLOAT_EQ(0, Sample(11, 0));
        EXPECT_FLOAT_EQ(0, Sample(9, 0.01f));
        EXPECT_FLOAT_EQ(0, Sample(11, 0.01f));
        EXPECT_FLOAT_EQ(0, Sample(9, 0.01f));
        EXPECT_FLOAT_EQ(100, Sample(13, 0.01f));
    }

    TEST_F(WeightedDerivativeTests, SkipsShortCallsAndResetsAfterInvalidInputOrReload)
    {
        ASSERT_TRUE(Load(1, {0}, {1}));
        EXPECT_FLOAT_EQ(0, Sample(2, 0));
        EXPECT_FLOAT_EQ(4, Sample(4, 0.5f));
        EXPECT_FLOAT_EQ(4, Sample(99, 0));
        EXPECT_FLOAT_EQ(4, Sample(99, -1));
        EXPECT_FLOAT_EQ(4, Sample(99, NAN));
        EXPECT_FLOAT_EQ(-2, Sample(2, 1));
        EXPECT_FLOAT_EQ(0, Sample(NAN, 1));
        EXPECT_FLOAT_EQ(0, Sample(10, 1));
        EXPECT_FLOAT_EQ(2, Sample(12, 1));
        ASSERT_TRUE(Load(1, {0}, {1}));
        EXPECT_FLOAT_EQ(0, Sample(40, 1));
    }

    TEST_F(WeightedDerivativeTests, ValidatesWeightsBeforeAllocatingHistory)
    {
        EXPECT_FALSE(Load(2, {}, {1, 2}));
        EXPECT_FALSE(Load(2, {0, 1}, {0, 0}));
        EXPECT_FALSE(Load(2, {0, 1}, {2, -1}));
        EXPECT_FALSE(Load(2, {0, 1}, {1, NAN}));
        EXPECT_FALSE(Load(2, {0}, {INFINITY}));
        EXPECT_FALSE(Load(0, {0, 1}, {1, 1}));
        EXPECT_FALSE(Load(8, {0, 1}, {1}));
        EXPECT_FALSE(Load(8, {-1, 1}, {1, 1}));
        EXPECT_FALSE(Load(8, {0, 0}, {1, 1}));
        EXPECT_FALSE(Load(8, {2, 1}, {1, 1}));
        EXPECT_FALSE(Load(8, {0, NAN}, {1, 1}));
        EXPECT_FALSE(Load(8, {0, INFINITY}, {1, 1}));
    }
}
