#include "gtest/gtest.h"
#include "InstructionImage.h"

using namespace OperationArchitecture;

namespace
{
    Interpreter interpreter;
    VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    static_assert(!Binding::Persistent<Operation_Copy>);

    TEST(CopyTests, CopiesTheCurrentValueAndTypeWithoutAnInstance)
    {
        InstructionImage image;
        image.leaf(10046);
        Root root{{1, 1}};
        ASSERT_TRUE(interpreter.Load(image.words.data(), image.bytes(), image.operations(),
            entries.data(), entries.size(), &root, 1));
        EXPECT_EQ(0u, interpreter.InstanceCount());
        const Operation<&interpreter> copy{root.Address};
        Variable source = UINT32_MAX;
        Variable result;
        Variable *args[]{&result, &source};
        copy.Execute(args);
        EXPECT_EQ(UINT32, result.Type);
        EXPECT_EQ(UINT32_MAX, uint32_t(result));
        source = 1.25f;
        EXPECT_EQ(UINT32_MAX, uint32_t(result));
        copy.Execute(args);
        EXPECT_EQ(FLOAT, result.Type);
        EXPECT_FLOAT_EQ(1.25f, float(result));

        Variable *same[]{&result, &result};
        copy.Execute(same);
        EXPECT_FLOAT_EQ(1.25f, float(result));
        interpreter.Clear();
    }

    TEST(CopyTests, RejectsRetiredPreviousInstruction)
    {
        InstructionImage image;
        image.leaf(10044);
        Root root{{1, 1}};
        EXPECT_FALSE(interpreter.Load(image.words.data(), image.bytes(), image.operations(),
            entries.data(), entries.size(), &root, 1));
        interpreter.Clear();
    }
}
