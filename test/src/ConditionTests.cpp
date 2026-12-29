#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

namespace UnitTests
{
    class ConditionTests : public testing::Test
    {
    protected:
        VariableMap map;
        Interpreter interpreter;
        Instruction image[2]{{Interpreter::Condition, 16}, {10010, 8}};
        OperationReference operation{&interpreter, image};

        void SetUp() override
        {
            Root root{4};
            ASSERT_TRUE(interpreter.Load(image, sizeof(image), CoreOperations.data(),
                CoreOperations.size(), map, &root, 1));
        }
    };

    TEST_F(ConditionTests, ReevaluatesConditionAndForwardsChildOutputsAndInputs)
    {
        Variable condition = false;
        Variable output = 99;
        Variable left = 5;
        Variable right = 2;
        Variable *variables[] = { &condition, &output, &left, &right };

        operation.Invoke(variables);
        EXPECT_EQ(99, static_cast<int>(output));

        condition = true;
        operation.Invoke(variables);
        EXPECT_EQ(7, static_cast<int>(output));
        EXPECT_TRUE(static_cast<bool>(condition));
        EXPECT_EQ(5, static_cast<int>(left));
        EXPECT_EQ(2, static_cast<int>(right));

        condition = false;
        left = 20;
        operation.Invoke(variables);
        EXPECT_EQ(7, static_cast<int>(output));

        condition = true;
        operation.Invoke(variables);
        EXPECT_EQ(22, static_cast<int>(output));
    }

    TEST_F(ConditionTests, FalseConditionDoesNotAccessChildVariables)
    {
        Variable condition = false;
        Variable *variables[] = { &condition };
        operation.Invoke(variables);
    }

    TEST_F(ConditionTests, UsesExistingBooleanVariableConversion)
    {
        Variable condition = 1;
        Variable output = 99;
        Variable left = 40;
        Variable right = 2;
        Variable *args[] = {&condition, &output, &left, &right};
        operation.Invoke(args);
        EXPECT_EQ(42, int(output));
        condition = 0;
        output = 99;
        operation.Invoke(args);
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
        static constexpr auto entry = Bind<Tracked>(50001);
        interpreter.Clear();
        image[1].Id = entry.Id;
        Root root{1};
        ASSERT_TRUE(interpreter.Load(image, sizeof(image), &entry, 1, map, &root, 1));
        EXPECT_EQ(1, live);
        interpreter.Clear();
        EXPECT_EQ(0, live);
    }

    TEST_F(ConditionTests, RejectsMissingConditionSlotOrChild)
    {
        Root root{3};
        EXPECT_FALSE(interpreter.Load(image, sizeof(image), CoreOperations.data(),
            CoreOperations.size(), map, &root, 1));
        image[0].Size = 8;
        EXPECT_FALSE(interpreter.Load(image, 8, CoreOperations.data(),
            CoreOperations.size(), map, &root, 1));
    }

    TEST(ConditionTestsLoad, InterpretsChildAndRejectsUnknownId)
    {
        Interpreter interpreter;
        VariableMap map;
        Root root{2};
        struct
        {
            Instruction condition;
            Instruction child;
            VariableType type;
            uint8_t pad[3];
            int16_t value;
            int16_t unused;
        }
            image{{Interpreter::Condition, 24}, {10005, 16}, INT16, {}, 250, 0};
        auto load = [&] { return interpreter.Load(&image, sizeof(image), CoreOperations.data(),
                                                  CoreOperations.size(), map, &root, 1); };
        ASSERT_TRUE(load());
        Variable condition = false;
        Variable output = 99;
        Variable *args[] = { &condition, &output };
        OperationReference run{&interpreter, root.Address};
        run.Invoke(args);
        EXPECT_EQ(99, static_cast<int>(output));
        condition = true;
        run.Invoke(args);
        EXPECT_EQ(250, static_cast<int>(output));
        interpreter.Clear();
        image.child.Id = 999;
        EXPECT_FALSE(load());
    }
}
