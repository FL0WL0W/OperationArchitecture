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
