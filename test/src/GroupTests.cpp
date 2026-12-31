#include "gtest/gtest.h"
#include "InstructionImage.h"

using namespace OperationArchitecture;

TEST(GroupTests, ExecutesAllChildrenInOrderWithTheSameFrame)
{
    // Accumulate into the first operand. (5 + 2) * 2 differs from (5 * 2) + 2.
    static Interpreter interpreter;
    static constexpr uint32_t ids[] = {10001, 10010, 10012};
    const struct
    {
        Instruction header;
        Operation_GroupConfig<&interpreter> config;
        Instruction add, multiply;
    } image{{0, 16}, {2}, {1, 4}, {2, 4}};
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(10001), Bind<Operation_Add>(10010), Bind<Operation_Multiply>(10012));
    Root root{{1, 2}};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
    Variable accumulator = 5;
    Variable operand = 2;
    Variable *args[] = {&accumulator, &accumulator, &operand};
    Operation<&interpreter>{root.Address}.Execute(args);
    EXPECT_EQ(14, int(accumulator));
    interpreter.Clear();
}

TEST(GroupTests, CountCoversExactlyTheImmediateChildren)
{
    static Interpreter interpreter;
    static constexpr auto entry = Bind<Operation_Group<&interpreter>>(10001);
    InstructionImage image;
    auto group = image.openGroup(2);
    auto nested = image.openGroup(1);
    image.leaf(10001, Operation_GroupConfig<&interpreter>{0});
    image.close(nested);
    image.leaf(10001, Operation_GroupConfig<&interpreter>{0});
    image.close(group);
    Root root{};
    auto load = [&] {
        return interpreter.Load(image.words.data(), image.bytes(), image.operations(), &entry, 1, &root, 1);
    };
    ASSERT_TRUE(load());
    Operation<&interpreter>{root.Address}.Execute();
    interpreter.Clear();

    for (uint32_t count : {0u, 1u, 3u, UINT32_MAX})
    {
        image.words[group + 1] = count;
        EXPECT_FALSE(load()) << count;
    }
    image.words[group + 1] = 2;
    image.words[nested + 1] = 2;
    EXPECT_FALSE(load()); // A nested group cannot consume its sibling.
}
