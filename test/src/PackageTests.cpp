#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(PackageTests, CombinesBoundVariablesWithForwardedInputs)
{
    struct
    {
        Instruction package;
        Instruction add;
        uint32_t ids[3];
    } image{{Interpreter::Package, 28}, {10010, 8}, {1, 2, 0}};
    VariableMap map;
    map.Initialize(2);
    Interpreter interpreter;
    Root root{1};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), CoreOperations.data(), CoreOperations.size(), map, &root, 1));
    OperationReference operation{&interpreter, root.Address};
    *map.Get(2) = 20;
    operation.Send(2);
    EXPECT_EQ(22, int(*map.Get(1)));
    *map.Get(2) = 5;
    operation.Send(2);
    EXPECT_EQ(7, int(*map.Get(1)));
}
