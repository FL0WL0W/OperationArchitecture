#include "gtest/gtest.h"
#include "Operations/Operation_UnitConversion.h"

using namespace OperationArchitecture;

TEST(Operation_UnitConversionTests, ChecksTheCalibrationSize)
{
    const Operation_UnitConversionConfig config{5, 5};
    const auto entry = Bind<Operation_UnitConversion>(10022);
    EXPECT_EQ((OperationSignature{1, 1}), entry.Validate({&config, sizeof(config)}));
    EXPECT_EQ(OperationSignature::Invalid(), entry.Validate({&config, sizeof(float)}));
}

TEST(Operation_UnitConversionTests, AppliesMultiplierAndAdder)
{
    const Operation_UnitConversionConfig config{5, 5};
    Instance<Operation_UnitConversion> operation(&config);
    EXPECT_FLOAT_EQ(30, float(operation.Execute(5)));
    EXPECT_FLOAT_EQ(55, float(operation.Execute(10)));
}
