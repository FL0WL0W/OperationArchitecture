#include "gtest/gtest.h"
#include "Operations/Operation_UnitConversion.h"

using namespace OperationArchitecture;

TEST(Operation_UnitConversionTests, ChecksTheCalibrationSize)
{
    const Operation_UnitConversionConfig config{5, 5};
    const auto entry = Bind<Operation_UnitConversion>(10022);
    ASSERT_TRUE(entry.ValidateConfig({0, sizeof(Instruction) + sizeof(config)}));
    EXPECT_EQ((OperationSignature{1, 1}), entry.OperationSignature({0, sizeof(Instruction) + sizeof(config)}));
    EXPECT_FALSE(entry.ValidateConfig({0, sizeof(Instruction) + sizeof(float)}));
}

TEST(Operation_UnitConversionTests, AppliesMultiplierAndAdder)
{
    const Operation_UnitConversionConfig config{5, 5};
    Instance<Operation_UnitConversion> operation(&config);
    EXPECT_FLOAT_EQ(30, float(operation.Execute(5)));
    EXPECT_FLOAT_EQ(55, float(operation.Execute(10)));
}
