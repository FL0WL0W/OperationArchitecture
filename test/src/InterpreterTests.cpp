#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(InterpreterTests, IndependentCallsToStatelessMath)
{
    VariableMap map;
    Interpreter interpreter;
    const Instruction config[] = {{10010, 8}, {10011, 8}};
    Root roots[] = {{3}, {3}};
    ASSERT_TRUE(interpreter.Load(config, sizeof(config), CoreOperations.data(), CoreOperations.size(), map, roots, 2));
    Variable result;
    Variable a = 5;
    Variable b = 2;
    Variable *args[] = {&result, &a, &b};
    OperationReference add{&interpreter, roots[0].Address};
    OperationReference subtract{&interpreter, roots[1].Address};
    add.Invoke(args);
    EXPECT_EQ(7, int(result));
    subtract.Invoke(args);
    EXPECT_EQ(3, int(result));
    a = 6;
    add.Invoke(args);
    EXPECT_EQ(8, int(result));
    subtract.Invoke(args);
    EXPECT_EQ(4, int(result));
    EXPECT_EQ(0u, interpreter.InstanceCount());
}
