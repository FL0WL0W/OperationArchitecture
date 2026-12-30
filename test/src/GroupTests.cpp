#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(GroupTests, ExecutesAllChildrenInOrderWithTheSameFrame)
{
    // Accumulate into the first operand. (5 + 2) * 2 differs from (5 * 2) + 2.
    const Instruction image[] = {{10001, 24}, {10010, 8}, {10012, 8}};
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(10001), Bind<Operation_Add>(10010), Bind<Operation_Multiply>(10012));
    Root root{{1, 2}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), entries.data(), entries.size(), &root, 1));
    Variable accumulator = 5;
    Variable operand = 2;
    Variable *args[] = {&accumulator, &accumulator, &operand};
    Operation<&interpreter>{root.Address}.Execute(args);
    EXPECT_EQ(14, int(accumulator));
    interpreter.Clear();
}
