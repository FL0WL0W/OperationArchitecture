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
}
