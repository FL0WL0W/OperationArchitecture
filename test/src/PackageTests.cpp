#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(PackageTests, CombinesBoundVariablesWithForwardedInputs)
{
    static constexpr uint32_t operations[] = {10000, 10010};
    struct
    {
        Instruction package;
        Instruction add;
        uint32_t ids[3];
    } image{{0, 20}, {1, 4}, {1, 2, 0}};
    static VariableMap map;
    map.Initialize(2);
    static Interpreter interpreter;
    constexpr auto &entries = CoreOperations<&map, &interpreter>;
    Root root{{0, 1}};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {operations, 2}, entries.data(), entries.size(), &root, 1));
    Operation<&interpreter> operation{root.Address};
    *map.Get(2) = 20;
    operation.Execute(2);
    EXPECT_EQ(22, int(*map.Get(1)));
    *map.Get(2) = 5;
    operation.Execute(2);
    EXPECT_EQ(7, int(*map.Get(1)));
    interpreter.Clear();
    map.Clear();
}

TEST(PackageTests, RejectsInvalidChildLengthSlotCountAndVariableId)
{
    static VariableMap map;
    static Interpreter interpreter;
    constexpr auto &entries = CoreOperations<&map, &interpreter>;
    map.Initialize(2);
    static constexpr uint32_t operations[] = {10000, 10010};
    struct
    {
        Instruction package;
        Instruction add;
        uint32_t ids[3];
    } image{{0, 20}, {1, 4}, {1, 2, 3}};
    Root root{{0, 1}};
    auto load = [&] {
        return interpreter.Load(&image, image.package.Size(), {operations, 2}, entries.data(), entries.size(), &root, 1);
    };
    EXPECT_FALSE(load());
    image.ids[2] = 0;
    image.package = {0, 16};
    EXPECT_FALSE(load());
    image.add = {1, 16};
    EXPECT_FALSE(load());
    image.package = {0, 4};
    EXPECT_FALSE(load());
    interpreter.Clear();
    map.Clear();
}
