#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(GroupTests, ExecutesAllChildrenInOrderWithTheSameFrame)
{
    // Accumulate into the first operand. (5 + 2) * 2 differs from (5 * 2) + 2.
    static constexpr uint32_t ids[] = {10001, 10010, 10012};
    const Instruction image[] = {{0, 12}, {1, 4}, {2, 4}};
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(10001), Bind<Operation_Add>(10010), Bind<Operation_Multiply>(10012));
    Root root{{1, 2}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
    Variable accumulator = 5;
    Variable operand = 2;
    Variable *args[] = {&accumulator, &accumulator, &operand};
    Operation<&interpreter>{root.Address}.Execute(args);
    EXPECT_EQ(14, int(accumulator));
    interpreter.Clear();
}
