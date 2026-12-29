#include "Tables.h"
#include "gtest/gtest.h"

using namespace OperationArchitecture;

TEST(TablesTests, ClampsToTheAvailableAxisPoints)
{
    const float axis[] = {1, 3};
    const float values[] = {10, 30};
    EXPECT_FLOAT_EQ(10, Tables::InterpolateTable1(0, axis, 2, values));
    EXPECT_FLOAT_EQ(30, Tables::InterpolateTable1(4, axis, 2, values));
    EXPECT_FLOAT_EQ(10, Tables::InterpolateTable1(4, axis, 1, values));
}

TEST(TablesTests, FindsEveryIntervalAtMaximumResolution)
{
    float axis[255];
    for (int i = 0; i < 255; ++i) axis[i] = float(i * i);
    for (int i = 1; i < 255; ++i)
    {
        const auto exact = Tables::Interpolate(axis[i], axis, 255);
        EXPECT_EQ(i - 1, exact.IndexL);
        EXPECT_EQ(i, exact.IndexH);
        EXPECT_FLOAT_EQ(1, exact.Multiplier);

        const auto between = Tables::Interpolate((axis[i-1] + axis[i]) / 2, axis, 255);
        EXPECT_EQ(i - 1, between.IndexL);
        EXPECT_EQ(i, between.IndexH);
        EXPECT_FLOAT_EQ(0.5f, between.Multiplier);
    }
}

TEST(TablesTests, ExactMatchUsesFirstOfRepeatedBreakpoints)
{
    const float axis[] = {0, 1, 1, 1, 3, 3};
    const float values[] = {0, 10, 20, 30, 40, 50};
    EXPECT_FLOAT_EQ(10, Tables::InterpolateTable1(1, axis, 6, values));
    EXPECT_FLOAT_EQ(35, Tables::InterpolateTable1(2, axis, 6, values));
    EXPECT_FLOAT_EQ(40, Tables::InterpolateTable1(3, axis, 6, values));
    EXPECT_FLOAT_EQ(50, Tables::InterpolateTable1(4, axis, 6, values));
}

TEST(TablesTests, RoundsIntegerResultsAfterInterpolation)
{
    const float axis[] = {0, 1};
    const int16_t positive[] = {1, 2};
    const int16_t negative[] = {-1, -2};
    EXPECT_EQ(2, Tables::InterpolateTable1(0.5f, axis, 2, positive));
    EXPECT_EQ(-2, Tables::InterpolateTable1(0.5f, axis, 2, negative));

    // Rounding each row first would turn the center value of 0.25 into 1.
    const uint8_t cells[] = {0, 1, 0, 0};
    EXPECT_EQ(0, Tables::InterpolateTable2(0.5f, axis, 2, 0.5f, axis, 2, cells));
}

TEST(TablesTests, ConvertsNonzeroInterpolatedValuesToTrue)
{
    const float axis[] = {0, 1};
    const bool values[] = {false, true};
    EXPECT_FALSE(Tables::InterpolateTable1(0, axis, 2, values));
    EXPECT_TRUE(Tables::InterpolateTable1(0.25f, axis, 2, values));
}
