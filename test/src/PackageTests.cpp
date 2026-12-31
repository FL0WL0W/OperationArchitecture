#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

TEST(PackageTests, CombinesBoundVariablesWithForwardedInputs)
{
    static Interpreter interpreter;
    static constexpr uint32_t operations[] = {10000, 10010};
    struct
    {
        Instruction package;
        Operation_PackageConfig<&interpreter> config;
        uint32_t ids[3];
        Instruction add;
    } image{{0, 24}, {3}, {1, 2, 0}, {1, 4}};
    static VariableMap map;
    map.Initialize(2);
    constexpr auto &entries = CoreOperations<&map, &interpreter>;
    Root root{{0, 1}};
    ASSERT_EQ(image.ids, image.config.Ids());
    ASSERT_EQ(&image.add, image.config.ChildAddress());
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
        Operation_PackageConfig<&interpreter> config;
        uint32_t ids[3];
        Instruction add;
    } image{{0, 24}, {3}, {1, 2, 3}, {1, 4}};
    Root root{{0, 1}};
    auto load = [&] {
        return interpreter.Load(&image, image.package.Size(), {operations, 2}, entries.data(), entries.size(), &root, 1);
    };
    EXPECT_FALSE(load()); // ID 3 is unbound.
    image.ids[2] = 0;
    ASSERT_TRUE(load());
    interpreter.Clear();

    for (uint32_t count : {4u, 255u, 256u, 0x40000003u, UINT32_MAX})
    {
        image.config.Count = count;
        EXPECT_FALSE(load()) << count;
    }
    image.config.Count = 3;
    image.add = {1, 16};
    EXPECT_FALSE(load()); // Child exceeds the package.
    image.add = {1, 4};
    image.package = {0, 20};
    EXPECT_FALSE(load()); // Missing child.
    image.config.Count = 2;
    image.ids[2] = Instruction{1, 4}.Word;
    EXPECT_FALSE(load()); // Two IDs cannot supply Add's three slots.
    image.package = {0, 24};
    EXPECT_FALSE(load()); // The child must end at the package boundary.
    image.package = {0, 4};
    EXPECT_FALSE(load()); // Missing count.
    interpreter.Clear();
    map.Clear();
}

TEST(PackageTests, ZeroIdsPlacesTheChildImmediatelyAfterTheCount)
{
    static VariableMap map;
    static Interpreter interpreter;
    constexpr auto &entries = CoreOperations<&map, &interpreter>;
    static constexpr uint32_t operations[] = {10000, 10001};
    const struct
    {
        Instruction package;
        Operation_PackageConfig<&interpreter> config;
        Instruction emptyGroup;
        Operation_GroupConfig<&interpreter> groupConfig;
    } image{{0, 16}, {0}, {1, 8}, {0}};
    Root root{};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {operations, 2}, entries.data(), entries.size(), &root, 1));
    Operation<&interpreter>{root.Address}.Execute();
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
}
