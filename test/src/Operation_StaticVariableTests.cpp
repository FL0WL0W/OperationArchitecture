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
    EXPECT_EQ((OperationSignature{1, 0}), entry.Validate({&scalar, sizeof(scalar)}));
    EXPECT_EQ((OperationSignature{1, 0}), entry.Validate({&small, sizeof(small)}));
    EXPECT_EQ((OperationSignature{1, 0}), entry.Validate({&large, sizeof(large)}));
    EXPECT_EQ(OperationSignature::Invalid(), entry.Validate({&large, sizeof(large)-4}));
    EXPECT_EQ(OperationSignature::Invalid(), entry.Validate({&small, sizeof(small)-4}));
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
