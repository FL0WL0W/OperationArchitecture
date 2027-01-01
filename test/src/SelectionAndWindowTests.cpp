#include "gtest/gtest.h"
#include "InstructionImage.h"
#include <cmath>
#include <limits>

using namespace OperationArchitecture;

namespace
{
    Interpreter interpreter;
    VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;

    TEST(SelectionTests, SelectsTheOriginalVariableAndPreservesMixedTypes)
    {
        EXPECT_EQ(UINT64, Operation_Select{}.Execute(true, UINT64_MAX, 0.25f).Type);
        EXPECT_EQ(FLOAT, Operation_Select{}.Execute(false, 0, 0.25f).Type);
        EXPECT_FALSE(bool(Operation_Minimum{}.Execute(true, false)));
        EXPECT_TRUE(bool(Operation_Maximum{}.Execute(false, true)));
        EXPECT_EQ(INT8, Operation_Minimum{}.Execute(int8_t{-2}, 0.25f).Type);
        EXPECT_EQ(UINT64_MAX, uint64_t(Operation_Maximum{}.Execute(-1, UINT64_MAX)));
        EXPECT_EQ(FLOAT, Operation_Clamp{}.Execute(1.0f, 1, 2).Type);
        EXPECT_EQ(INT16, Operation_Clamp{}.Execute(-2.5, int16_t{0}, 2).Type);
        EXPECT_DOUBLE_EQ(1.75, double(Operation_Clamp{}.Execute(3, 1, 1.75)));
        EXPECT_TRUE(std::isnan(float(Operation_Clamp{}.Execute(1, 3, 2))));
    }

    TEST(SelectionTests, PreservesNonfiniteSignalsForFaultHandling)
    {
        const Operation_IsFinite finite;
        EXPECT_TRUE(finite.Execute(UINT64_MAX));
        EXPECT_TRUE(finite.Execute(false));
        EXPECT_TRUE(finite.Execute(std::numeric_limits<double>::max()));
        EXPECT_FALSE(finite.Execute(Variable{}));
        EXPECT_FALSE(finite.Execute(INFINITY));
        EXPECT_FALSE(finite.Execute(Operation_Minimum{}.Execute(0, NAN)));
        EXPECT_FALSE(finite.Execute(Operation_Maximum{}.Execute(NAN, 0)));
        EXPECT_FALSE(finite.Execute(Operation_Clamp{}.Execute(NAN, 0, 1)));
        EXPECT_FALSE(finite.Execute(Operation_Clamp{}.Execute(0, 0, NAN)));
    }

    TEST(SelectionTests, AbsoluteHandlesSignedMinimaWithoutOverflow)
    {
        const Operation_Absolute absolute;
        EXPECT_EQ(UINT8, absolute.Execute(int8_t{-128}).Type);
        EXPECT_EQ(128u, unsigned(absolute.Execute(int8_t{-128})));
        EXPECT_EQ(32768u, unsigned(absolute.Execute(int16_t{-32768})));
        EXPECT_EQ(1u << 31, unsigned(absolute.Execute(INT32_MIN)));
        EXPECT_EQ(uint64_t{1} << 63, uint64_t(absolute.Execute(INT64_MIN)));
        EXPECT_EQ(INT16, absolute.Execute(int16_t{-12}).Type);
        EXPECT_EQ(UINT64_MAX, uint64_t(absolute.Execute(UINT64_MAX)));
        EXPECT_FALSE(std::signbit(float(absolute.Execute(-0.0f))));
        EXPECT_DOUBLE_EQ(12.345678901, double(absolute.Execute(-12.345678901)));
    }

    TEST(SelectionTests, EdgesRequireATransitionAndLastOneCall)
    {
        Operation_RisingEdge rise;
        Operation_FallingEdge fall;
        EXPECT_FALSE(rise.Execute(true));
        EXPECT_FALSE(fall.Execute(false));
        EXPECT_FALSE(rise.Execute(false));
        EXPECT_FALSE(fall.Execute(true));
        EXPECT_TRUE(rise.Execute(true));
        EXPECT_TRUE(fall.Execute(false));
        EXPECT_FALSE(rise.Execute(true));
        EXPECT_FALSE(fall.Execute(false));
    }

    class SampleWindowTests : public testing::Test
    {
    protected:
        InstructionImage image;
        Operation<&interpreter> operation;

        bool Load(uint32_t id, uint16_t samples)
        {
            interpreter.Clear();
            image = {};
            image.leaf(id, samples);
            Root root{{static_cast<uint8_t>(id == 10043 ? 2 : 1), 1}};
            const bool ok = interpreter.Load(image.words.data(), image.bytes(), image.operations(),
                entries.data(), entries.size(), &root, 1);
            operation.Address = root.Address;
            return ok;
        }

        void TearDown() override { interpreter.Clear(); }
    };

    TEST_F(SampleWindowTests, RejectsEmptyAndUndersizedWindows)
    {
        for (unsigned id = 10040; id <= 10043; ++id) EXPECT_FALSE(Load(id, 0));
        EXPECT_FALSE(Load(10043, 1));
        ASSERT_TRUE(Load(10040, 1));
        EXPECT_FLOAT_EQ(7, operation.Execute<float>(7));
        EXPECT_FLOAT_EQ(-3, operation.Execute<float>(-3));
        const auto bytes = interpreter.StateBytes();
        ASSERT_TRUE(Load(10040, 17));
        EXPECT_EQ(bytes + 16 * sizeof(float), interpreter.StateBytes());
    }

    TEST_F(SampleWindowTests, StatisticsTrackOnlyTheLastNSamples)
    {
        for (unsigned id = 10040; id <= 10042; ++id)
        {
            ASSERT_TRUE(Load(id, 5));
            std::vector<float> samples;
            for (int i = 0; i < 100; ++i)
            {
                const float input = (i * 7) % 23 - 12;
                samples.push_back(input);
                if (samples.size() > 5) samples.erase(samples.begin());
                float sum = 0;
                for (float x : samples) sum += x;
                const float expected = id == 10040 ? sum / samples.size() :
                    id == 10041 ? *std::min_element(samples.begin(), samples.end()) :
                                  *std::max_element(samples.begin(), samples.end());
                EXPECT_FLOAT_EQ(expected, operation.Execute<float>(input));
            }
            EXPECT_TRUE(std::isnan(operation.Execute<float>(INFINITY)));
            EXPECT_FLOAT_EQ(-1, operation.Execute<float>(-1));
            EXPECT_FLOAT_EQ(id == 10040 ? 0 : id == 10041 ? -1 : 1, operation.Execute<float>(1));
        }
    }

    TEST_F(SampleWindowTests, LargestSignedStepPrefersNewestAndExpiresAcrossWrap)
    {
        ASSERT_TRUE(Load(10043, 3));
        const auto sample = [&](float input) { return operation.Execute<float, float>(input); };
        EXPECT_EQ(std::make_tuple(2.f, 2.f), sample(2));
        EXPECT_EQ(std::make_tuple(2.f, 7.f), sample(7));
        EXPECT_EQ(std::make_tuple(7.f, 12.f), sample(12));
        EXPECT_EQ(std::make_tuple(7.f, 12.f), sample(4));
        EXPECT_EQ(std::make_tuple(4.f, 3.f), sample(3));
        EXPECT_EQ(std::make_tuple(3.f, 9.f), sample(9));
        const auto invalid = sample(NAN);
        EXPECT_TRUE(std::isnan(std::get<0>(invalid)));
        EXPECT_TRUE(std::isnan(std::get<1>(invalid)));
        EXPECT_EQ(std::make_tuple(5.f, 5.f), sample(5));
    }
}
