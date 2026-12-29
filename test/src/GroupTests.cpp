#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(GroupTests, ExecutesAllChildrenInOrderWithTheSameFrame)
{
    // Accumulate into the first operand. (5 + 2) * 2 differs from (5 * 2) + 2.
    const Instruction image[] = {{Interpreter::Group, 24}, {10010, 8}, {10012, 8}};
    VariableMap map;
    Interpreter interpreter;
    Root root{3};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), CoreOperations.data(), CoreOperations.size(), map, &root, 1));
    Variable accumulator = 5;
    Variable operand = 2;
    Variable *args[] = {&accumulator, &accumulator, &operand};
    OperationReference{&interpreter, root.Address}.Invoke(args);
    EXPECT_EQ(14, int(accumulator));
}
