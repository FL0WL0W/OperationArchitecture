#include "gtest/gtest.h"
#include "Operations/Operation_Math.h"
using namespace OperationArchitecture;

namespace UnitTests
{
    TEST(Operation_MathTests, WhenAdding_OperationAdds)
    {
        ASSERT_EQ(7, int(Operation_Add{}.Execute(5, 2)));
        ASSERT_EQ(8, int(Operation_Add{}.Execute(6, 2)));
    }

    TEST(Operation_MathTests, WhenSubtracting_OperationSubtracts)
    {
        ASSERT_EQ(3, int(Operation_Subtract{}.Execute(5, 2)));
    }

    TEST(Operation_MathTests, WhenMultiplying_OperationMultiplies)
    {
        ASSERT_EQ(10, int(Operation_Multiply{}.Execute(5, 2)));
    }

    TEST(Operation_MathTests, WhenDividing_OperationDivides)
    {
        ASSERT_EQ(2, int(Operation_Divide{}.Execute(5, 2)));
    }

    TEST(Operation_MathTests, SquareRootReturnsFractionalResultsForIntegers)
    {
        const auto small = Operation_SquareRoot{}.Execute(uint8_t{2});
        EXPECT_EQ(FLOAT, small.Type);
        EXPECT_FLOAT_EQ(1.41421356f, float(small));
        const auto word = Operation_SquareRoot{}.Execute(uint32_t{16777217});
        EXPECT_EQ(FLOAT, word.Type);
        EXPECT_FLOAT_EQ(4096.0f, float(word));
        const auto wide = Operation_SquareRoot{}.Execute(uint64_t{16777217});
        EXPECT_EQ(DOUBLE, wide.Type);
        EXPECT_DOUBLE_EQ(std::sqrt(16777217u), double(wide));
    }

    TEST(Operation_MathTests, SquareRootPreservesFloatingPointPrecision)
    {
        const auto single = Operation_SquareRoot{}.Execute(2.25f);
        EXPECT_EQ(FLOAT, single.Type);
        EXPECT_FLOAT_EQ(1.5f, float(single));
        const auto precise = Operation_SquareRoot{}.Execute(2.0);
        EXPECT_EQ(DOUBLE, precise.Type);
        EXPECT_DOUBLE_EQ(1.4142135623730951, double(precise));
    }

    TEST(Operation_MathTests, SquareRootHandlesZeroAndNegativeInputs)
    {
        EXPECT_FLOAT_EQ(0.0f, float(Operation_SquareRoot{}.Execute(0)));
        EXPECT_TRUE(std::isnan(float(Operation_SquareRoot{}.Execute(-1))));
        EXPECT_TRUE(std::isnan(float(Operation_SquareRoot{}.Execute(-1.0f))));
        EXPECT_EQ(VOID, Operation_SquareRoot{}.Execute(Variable{}).Type);
    }

    TEST(Operation_MathTests, WhenAnding_OperationAnds)
    {
        ASSERT_EQ(0, int(Operation_And{}.Execute(5, 2)));
    }

    TEST(Operation_MathTests, WhenOring_OperationOrs)
    {
        ASSERT_EQ(7, int(Operation_Or{}.Execute(5, 2)));
        ASSERT_EQ(6, int(Operation_Or{}.Execute(6, 2)));
    }

    TEST(Operation_MathTests, WhenGreaterThan_OperationReturnsGreaterThan)
    {
        ASSERT_EQ(true,  Operation_GreaterThan{}.Execute(5, 2));
        ASSERT_EQ(false, Operation_GreaterThan{}.Execute(5, 5));
        ASSERT_EQ(false, Operation_GreaterThan{}.Execute(2, 5));
    }

    TEST(Operation_MathTests, WhenLessThan_OperationReturnsLessThan)
    {
        ASSERT_EQ(false, Operation_LessThan{}.Execute(5, 2));
        ASSERT_EQ(false, Operation_LessThan{}.Execute(5, 5));
        ASSERT_EQ(true,  Operation_LessThan{}.Execute(2, 5));
    }

    TEST(Operation_MathTests, WhenEqual_OperationReturnsEqual)
    {
        ASSERT_EQ(false, Operation_Equal{}.Execute(5, 2));
        ASSERT_EQ(true,  Operation_Equal{}.Execute(5, 5));
        ASSERT_EQ(false, Operation_Equal{}.Execute(2, 5));
    }

    TEST(Operation_MathTests, WhenGreaterThanOrEqual_OperationReturnsGreaterThanOrEqual)
    {
        ASSERT_EQ(true,  Operation_GreaterThanOrEqual{}.Execute(5, 2));
        ASSERT_EQ(true,  Operation_GreaterThanOrEqual{}.Execute(5, 5));
        ASSERT_EQ(false, Operation_GreaterThanOrEqual{}.Execute(2, 5));
    }

    TEST(Operation_MathTests, WhenLessThanOrEqual_OperationReturnsLessThanOrEqual)
    {
        ASSERT_EQ(false, Operation_LessThanOrEqual{}.Execute(5, 2));
        ASSERT_EQ(true,  Operation_LessThanOrEqual{}.Execute(5, 5));
        ASSERT_EQ(true,  Operation_LessThanOrEqual{}.Execute(2, 5));
    }

    TEST(Operation_MathTests, WhenNotting_OperationNots)
    {
        ASSERT_EQ(true,  Operation_Not{}.Execute(false));
        ASSERT_EQ(false,  Operation_Not{}.Execute(true));
        ASSERT_EQ(true,  Operation_Not{}.Execute(0));
        ASSERT_EQ(false, Operation_Not{}.Execute(1));
    }

    TEST(Operation_MathTests, NotEqualComparesTheInputValues)
    {
        EXPECT_TRUE(Operation_NotEqual{}.Execute(5, 2));
        EXPECT_FALSE(Operation_NotEqual{}.Execute(5, 5));
    }

    TEST(Operation_MathTests, ModuloWrapsWithTheSignOfThePeriod)
    {
        const Operation_Modulo mod;
        EXPECT_EQ(350, int(mod.Execute(int8_t{-10}, uint16_t{360})));
        EXPECT_EQ(-10, int(mod.Execute(350, -360)));
        EXPECT_EQ(0, int(mod.Execute(-720, 360)));
        EXPECT_EQ(1u, uint32_t(mod.Execute(17u, 4)));
        EXPECT_EQ(UINT8, mod.Execute(17u, uint8_t{4}).Type);
        EXPECT_EQ(FLOAT, mod.Execute(10, 360.f).Type);
        EXPECT_FLOAT_EQ(359.75f, float(mod.Execute(-0.25f, 360)));
        EXPECT_DOUBLE_EQ(719.999999999, double(mod.Execute(-1e-9, 720.f)));
        EXPECT_FALSE(std::signbit(double(mod.Execute(-720., 360))));
    }

    TEST(Operation_MathTests, ModuloKeepsWideIntegerPrecisionAndHandlesInvalidValues)
    {
        const Operation_Modulo mod;
        EXPECT_EQ(15u, uint32_t(mod.Execute(UINT64_MAX, 16)));
        EXPECT_EQ(UINT64_MAX - 1, uint64_t(mod.Execute(-1, UINT64_MAX)));
        EXPECT_EQ(0, int(mod.Execute(INT64_MIN, -1)));
        EXPECT_EQ(INT64_MIN + 1, int64_t(mod.Execute(1, INT64_MIN)));
        EXPECT_EQ(-1, int(mod.Execute(UINT64_MAX, -2)));
        EXPECT_TRUE(std::isnan(float(mod.Execute(2, 0))));
        EXPECT_TRUE(std::isnan(double(mod.Execute(2., 0))));
        EXPECT_TRUE(std::isnan(float(mod.Execute(2, INFINITY))));
        EXPECT_EQ(VOID, mod.Execute(Variable{}, 1).Type);
    }
}
