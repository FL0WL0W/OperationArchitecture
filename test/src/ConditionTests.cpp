#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

namespace UnitTests
{
    class ConditionTests : public testing::Test
    {
    protected:
        inline static Interpreter interpreter;
        static constexpr auto entries = MakeOperations(
            Bind<Operation_Add>(10010), Bind<Operation_Condition<&interpreter>>(10023));
        Instruction image[2]{{10023, 16}, {10010, 8}};
        Operation<&interpreter> operation{image};

        void TearDown() override { interpreter.Clear(); }

        void SetUp() override
        {
            Root root{{1, 3, 1}};
            ASSERT_TRUE(interpreter.Load(image, sizeof(image), entries.data(),
                entries.size(), &root, 1));
        }
    };

    TEST_F(ConditionTests, ReevaluatesConditionAndForwardsChildOutputsAndInputs)
    {
        Variable condition = false;
        Variable output = 99;
        Variable left = 5;
        Variable right = 2;
        Variable *variables[] = { &condition, &output, &left, &right };

        operation.Execute(variables);
        EXPECT_EQ(99, static_cast<int>(output));

        condition = true;
        operation.Execute(variables);
        EXPECT_EQ(7, static_cast<int>(output));
        EXPECT_TRUE(static_cast<bool>(condition));
        EXPECT_EQ(5, static_cast<int>(left));
        EXPECT_EQ(2, static_cast<int>(right));

        condition = false;
        left = 20;
        operation.Execute(variables);
        EXPECT_EQ(7, static_cast<int>(output));

        condition = true;
        operation.Execute(variables);
        EXPECT_EQ(22, static_cast<int>(output));
    }

    TEST_F(ConditionTests, FalseConditionDoesNotAccessChildVariables)
    {
        Variable condition = false;
        Variable *variables[] = { &condition };
        operation.Execute(variables);
    }

    TEST_F(ConditionTests, UsesExistingBooleanVariableConversion)
    {
        Variable condition = 1;
        Variable output = 99;
        Variable left = 40;
        Variable right = 2;
        Variable *args[] = {&condition, &output, &left, &right};
        operation.Execute(args);
        EXPECT_EQ(42, int(output));
        condition = 0;
        output = 99;
        operation.Execute(args);
        EXPECT_EQ(99, int(output));
    }

    TEST_F(ConditionTests, ClearDestroysChildEvenWhenConditionNeverRan)
    {
        static int live;
        struct Tracked
        {
            int state = 0;
            Tracked() { ++live; }
            ~Tracked() { --live; }
            void Execute() { ++state; }
        };
        static constexpr auto tracked = MakeOperations(
            Bind<Operation_Condition<&interpreter>>(10023), Bind<Tracked>(50001));
        interpreter.Clear();
        image[1].Id = 50001;
        Root root{{0, 1}};
        ASSERT_TRUE(interpreter.Load(image, sizeof(image), tracked.data(), tracked.size(), &root, 1));
        EXPECT_EQ(1, live);
        interpreter.Clear();
        EXPECT_EQ(0, live);
    }

    TEST_F(ConditionTests, RejectsMissingConditionSlotOrChild)
    {
        Root root{{1, 2}};
        EXPECT_FALSE(interpreter.Load(image, sizeof(image), entries.data(),
            entries.size(), &root, 1));
        image[0].Size = 8;
        EXPECT_FALSE(interpreter.Load(image, 8, entries.data(),
            entries.size(), &root, 1));
    }

    TEST(ConditionTestsLoad, InterpretsChildAndRejectsUnknownId)
    {
        static Interpreter interpreter;
        static constexpr auto entries = MakeOperations(
            Bind<Operation_StaticVariable>(10005), Bind<Operation_Condition<&interpreter>>(10023));
        Root root{{1, 1, 1}};
        struct
        {
            Instruction condition;
            Instruction child;
            VariableType type;
            uint8_t pad[3];
            int16_t value;
            int16_t unused;
        }
            image{{10023, 24}, {10005, 16}, INT16, {}, 250, 0};
        auto load = [&] { return interpreter.Load(&image, sizeof(image), entries.data(),
                                                  entries.size(), &root, 1); };
        ASSERT_TRUE(load());
        Variable condition = false;
        Variable output = 99;
        Variable *args[] = { &condition, &output };
        Operation<&interpreter> run{root.Address};
        run.Execute(args);
        EXPECT_EQ(99, static_cast<int>(output));
        condition = true;
        run.Execute(args);
        EXPECT_EQ(250, static_cast<int>(output));
        interpreter.Clear();
        image.child.Id = 999;
        EXPECT_FALSE(load());
    }
}
