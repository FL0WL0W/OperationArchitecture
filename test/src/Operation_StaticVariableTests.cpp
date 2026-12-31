#include "gtest/gtest.h"
#include "Operations/Operation_StaticVariable.h"

using namespace OperationArchitecture;

namespace
{
    struct Small
    {
        int32_t id;
        float value;
    };
    struct Large
    {
        int32_t id;
        float value;
        bool enabled;
    };
    struct
    {
        Operation_StaticVariableConfig config;
        int16_t value;
        uint16_t padding;
    } scalar{{INT16, {}}, 250, 0};
    struct
    {
        Operation_StaticVariableConfig config;
        Small value;
    } small{{OTHER, {}}, {1349, 103.2f}};
    struct
    {
        Operation_StaticVariableConfig config;
        uint32_t length;
        Large value;
    } large{{BIGOTHER, {}}, sizeof(Large), {1339, 102.2f, true}};
}

TEST(Operation_StaticVariableTests, ChecksPayloadLengths)
{
    const auto entry = Bind<Operation_StaticVariable>(10005);
    ASSERT_TRUE(scalar.config.Validate(sizeof(scalar)));
    ASSERT_TRUE(small.config.Validate(sizeof(small)));
    ASSERT_TRUE(large.config.Validate(sizeof(large)));
    EXPECT_EQ((OperationSignature{1, 0}), entry.OperationSignature({0, sizeof(Instruction) + sizeof(scalar)}));
    EXPECT_FALSE(large.config.Validate(sizeof(large) - 4));
    EXPECT_FALSE(small.config.Validate(sizeof(small) - 4));
}

TEST(Operation_StaticVariableTests, AlignsDoubleAfterTypeAndReservedBytes)
{
    struct alignas(8)
    {
        Operation_StaticVariableConfig config;
        double value;
    } image{{DOUBLE, {}}, 1234.5};
    ASSERT_TRUE(image.config.Validate(sizeof(image)));
    EXPECT_FALSE(image.config.Validate(sizeof(image) - 4));
    EXPECT_DOUBLE_EQ(image.value, static_cast<double>(Instance<Operation_StaticVariable>(&image.config).Execute()));
}

TEST(Operation_StaticVariableTests, ReturnsScalarAndStructuredValues)
{
    EXPECT_EQ(250, int(Instance<Operation_StaticVariable>(&scalar.config).Execute()));
    const Small x = Instance<Operation_StaticVariable>(&small.config).Execute();
    EXPECT_EQ(1349, x.id);
    EXPECT_FLOAT_EQ(103.2f, x.value);
    const Large y = Instance<Operation_StaticVariable>(&large.config).Execute();
    EXPECT_EQ(1339, y.id);
    EXPECT_FLOAT_EQ(102.2f, y.value);
    EXPECT_TRUE(y.enabled);
}
