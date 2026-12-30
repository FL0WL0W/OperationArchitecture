#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"

using namespace OperationArchitecture;

namespace
{
    struct RawAdd
    {
        static constexpr OperationSignature Signature{1, 2};

        void Execute(Variable **args) const
        {
            *args[0] = *args[1] + *args[2];
        }
    };
}

TEST(InterpreterTests, RawExecuteUsesDeclaredVariableCountAndPreservesAliases)
{
    static Interpreter interpreter;
    static constexpr auto entry = Bind<RawAdd>(1);
    const Instruction instruction{entry.Id, 8};
    Root root{{1, 1}};
    EXPECT_FALSE(interpreter.Load(&instruction, sizeof(instruction), &entry, 1, &root, 1));
    root.Signature = {1, 2};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), &entry, 1, &root, 1));
    Operation<&interpreter> add{root.Address};
    Variable accumulator = 5;
    Variable increment = 2;
    Variable *args[] = {&accumulator, &accumulator, &increment};
    add.Execute(args);
    EXPECT_EQ(7, int(accumulator));
    EXPECT_FLOAT_EQ(4.5f, add.Execute<float>(uint8_t{1}, 3.5f));
    interpreter.Clear();
}

TEST(InterpreterTests, IndependentCallsToStatelessMath)
{
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Operation_Add>(10010), Bind<Operation_Subtract>(10011));
    const Instruction config[] = {{10010, 8}, {10011, 8}};
    Root roots[] = {{{1, 2}}, {{1, 2}}};
    ASSERT_TRUE(interpreter.Load(config, sizeof(config), entries.data(), entries.size(), roots, 2));
    Variable result;
    Variable a = 5;
    Variable b = 2;
    Variable *args[] = {&result, &a, &b};
    Operation<&interpreter> add{roots[0].Address};
    Operation<&interpreter> subtract{roots[1].Address};
    add.Execute(args);
    EXPECT_EQ(7, int(result));
    subtract.Execute(args);
    EXPECT_EQ(3, int(result));
    a = 6;
    add.Execute(args);
    EXPECT_EQ(8, int(result));
    subtract.Execute(args);
    EXPECT_EQ(4, int(result));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    EXPECT_FLOAT_EQ(4.5f, add.Execute<float>(uint8_t{1}, 3.5f));
    interpreter.Clear();
}

TEST(InterpreterTests, DispatchSkipsGapsAndIsRebuiltOnLoad)
{
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Add>(1), nullptr, Bind<Operation_Subtract>(3),
        Bind<Operation_Multiply>(4), Bind<Operation_Add>(UINT32_MAX));
    static_assert(entries.size() == 4);
    Root root{{1, 2}};
    for (uint32_t id : {0u, 2u, 5u, UINT32_MAX - 1})
    {
        const Instruction missing{id, 8};
        EXPECT_FALSE(interpreter.Load(&missing, sizeof(missing), entries.data(), entries.size(), &root, 1));
        EXPECT_EQ(nullptr, root.Address);
    }

    const Instruction image[] = {{1, 8}, {3, 8}, {4, 8}, {UINT32_MAX, 8}};
    Root roots[] = {{{1, 2}}, {{1, 2}}, {{1, 2}}, {{1, 2}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), entries.data(), entries.size(), roots, 4));
    const int expected[] = {7, 3, 10, 7};
    for (size_t i = 0; i < 4; ++i)
        EXPECT_EQ(expected[i], Operation<&interpreter>{roots[i].Address}.Execute<int>(5, 2));

    static constexpr auto replacement = Bind<Operation_Subtract>(1);
    ASSERT_TRUE(interpreter.Load(image, sizeof(Instruction), &replacement, 1, &root, 1));
    EXPECT_EQ(3, Operation<&interpreter>{root.Address}.Execute<int>(5, 2));
    interpreter.Clear();
}

TEST(InterpreterTests, TypedCallsKeepOutputsBeforeInputs)
{
    struct Calculate
    {
        std::tuple<float, bool, int32_t> Execute(float value, uint8_t scale, int32_t offset)
        {
            return {value * scale + offset, value < 0, offset};
        }
    };
    static Interpreter interpreter;
    static_assert(Binding::Method<Calculate>::Signature == OperationSignature{3, 3});
    static constexpr auto entry = Bind<Calculate>(50001);
    const Instruction instruction{entry.Id, 8};
    Root root{{3, 3}};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), &entry, 1, &root, 1));
    Operation<&interpreter> operation{root.Address};
    const auto [result, negative, offset] = operation.Execute<float, bool, int32_t>(-1.5f, uint8_t{4}, 7);
    EXPECT_FLOAT_EQ(1.0f, result);
    EXPECT_TRUE(negative);
    EXPECT_EQ(7, offset);

    using Results = std::tuple<float, bool, int32_t>;
    EXPECT_EQ(Results(8.5f, false, -2), operation.Execute<Results>(3.5f, uint8_t{3}, -2));
    interpreter.Clear();
}

TEST(InterpreterTests, InlineOperationsUseTheirRegisteredIdsAndVariableMaps)
{
    static Interpreter first;
    static Interpreter second;
    static VariableMap firstMap;
    static VariableMap secondMap;
    static constexpr auto a = MakeOperations(
        Bind<Operation_Package<&firstMap, &first>>(1),
        Bind<Operation_Group<&first>>(2),
        Bind<Operation_Condition<&first>>(3),
        Bind<Operation_Add>(4));
    static constexpr auto b = MakeOperations(
        Bind<Operation_Package<&secondMap, &second>>(1),
        Bind<Operation_Group<&second>>(2),
        Bind<Operation_Condition<&second>>(3),
        Bind<Operation_Add>(4));
    const struct
    {
        Instruction group;
        Instruction package;
        Instruction condition;
        Instruction add;
        uint32_t ids[4];
    } image{{2, 48}, {1, 40}, {3, 16}, {4, 8}, {1, 2, 3, 0}};

    firstMap.Initialize(3);
    secondMap.Initialize(3);
    *firstMap.Get(1) = true;
    *firstMap.Get(3) = 10;
    *secondMap.Get(1) = false;
    *secondMap.Get(2) = 7;
    *secondMap.Get(3) = 20;
    Root root{{0, 1}};
    ASSERT_TRUE(first.Load(&image, sizeof(image), a.data(), a.size(), &root, 1));
    ASSERT_TRUE(second.Load(&image, sizeof(image), b.data(), b.size(), &root, 1));
    Operation<&first>{root.Address}.Execute(2);
    Operation<&second>{root.Address}.Execute(3);
    EXPECT_EQ(12, int(*firstMap.Get(2)));
    EXPECT_EQ(7, int(*secondMap.Get(2)));
    *secondMap.Get(1) = true;
    Operation<&second>{root.Address}.Execute(3);
    EXPECT_EQ(23, int(*secondMap.Get(2)));
    EXPECT_EQ(0u, first.InstanceCount());
    EXPECT_EQ(0u, second.InstanceCount());
    first.Clear();
    second.Clear();
    firstMap.Clear();
    secondMap.Clear();
}

TEST(InterpreterTests, EveryLookupWorksAfterAnyOtherLookupOrRowChange)
{
    struct Read : ConfiguredOperation<uint32_t>
    {
        uint32_t Execute() const { return Configuration(); }
    };
    struct Item
    {
        Instruction instruction;
        uint32_t value;
    };
    static Interpreter interpreter;
    static constexpr auto entry = Bind<Read>(1);
    constexpr size_t count = 9;
    Item image[count];
    Root roots[count];
    uint32_t overrides[count];
    for (uint32_t i = 0; i < count; ++i)
    {
        image[i] = {{1, sizeof(Item)}, i};
        roots[i] = {{1, 0}};
        overrides[i] = i + 100;
    }
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), &entry, 1, roots, count));
    auto read = [&](size_t i) {
        return Operation<&interpreter>{roots[i].Address}.Execute<uint32_t>();
    };

    // Leave gaps before, between and after the stored rows.
    for (size_t i : {5, 1, 7, 3})
    {
        ASSERT_TRUE(interpreter.Override(roots[i].Address, &overrides[i], sizeof(uint32_t)));
        EXPECT_EQ(overrides[i], read(i));
    }
    for (size_t from = 0; from < count; ++from)
    {
        for (size_t to = 0; to < count; ++to)
        {
            EXPECT_EQ(from % 2 ? overrides[from] : from, read(from));
            EXPECT_EQ(to % 2 ? overrides[to] : to, read(to));
        }
    }

    for (size_t i : {3, 1, 5, 7})
    {
        EXPECT_EQ(overrides[7], read(7));
        ASSERT_TRUE(interpreter.Reset(roots[i].Address));
        EXPECT_EQ(i, read(i));
    }
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
}

TEST(InterpreterTests, GroupResumesAfterNestedCallMovesCursorPastItsChildren)
{
    static Interpreter interpreter;
    static Operation<&interpreter> callback;
    static int callbackResult;
    struct Counter
    {
        int calls = 0;
        int Execute() { return ++calls; }
    };
    struct InvokeCallback
    {
        void Execute() { callbackResult = callback.Execute<int>(); }
    };
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(1), Bind<Counter>(2), Bind<InvokeCallback>(3));
    const Instruction image[] = {{1, 32}, {2, 8}, {3, 8}, {2, 8}, {2, 8}};
    Root roots[] = {{{1, 0}}, {{1, 0}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), entries.data(), entries.size(), roots, 2));
    Operation<&interpreter> group{roots[0].Address};
    callback = {roots[1].Address};
    EXPECT_EQ(1, callback.Execute<int>());
    EXPECT_EQ(1, group.Execute<int>());
    EXPECT_EQ(2, callbackResult);
    EXPECT_EQ(2, group.Execute<int>());
    EXPECT_EQ(3, callbackResult);
    interpreter.Clear();
    callback = {};
}

namespace
{
    struct LifecycleConfig
    {
        int32_t Value;
        bool Valid() const { return Value >= 0; }
    };

    struct LifecycleOperation : ConfiguredOperation<LifecycleConfig>
    {
        static inline int constructed;
        static inline int destroyed;
        static inline int initialized;
        static inline int active;
        bool started = false;

        LifecycleOperation() { ++constructed; }
        ~LifecycleOperation()
        {
            if (started) --active;
            ++destroyed;
        }

        bool Initialize()
        {
            ++initialized;
            if (!Configuration().Value) return false;
            started = true;
            ++active;
            return true;
        }

        int Execute() const { return started ? Configuration().Value : -1; }
    };
}

TEST(InterpreterTests, ValidatesAllRootsBeforeInitializationAndReusesTheValidatedInstances)
{
    static Interpreter interpreter;
    static constexpr auto entry = Bind<LifecycleOperation>(1);
    static_assert(entry.Persistent);
    struct Item
    {
        Instruction instruction{1, 12};
        LifecycleConfig config;
    };
    Item image[] = {{{1, 12}, {7}}, {{1, 12}, {-1}}, {{1, 12}, {9}}};
    Root roots[] = {{{1, 0}}, {{1, 0}}, {{1, 0}}};
    auto load = [&] {
        LifecycleOperation::constructed = 0;
        LifecycleOperation::destroyed = 0;
        LifecycleOperation::initialized = 0;
        return interpreter.Load(image, sizeof(image), &entry, 1, roots, 3);
    };

    EXPECT_FALSE(load());
    EXPECT_EQ(0, LifecycleOperation::initialized);
    EXPECT_EQ(LifecycleOperation::constructed, LifecycleOperation::destroyed);
    EXPECT_EQ(0u, interpreter.InstanceCount());

    image[1].config.Value = 0;
    EXPECT_FALSE(load());
    EXPECT_EQ(2, LifecycleOperation::initialized);
    EXPECT_EQ(0, LifecycleOperation::active);
    EXPECT_EQ(3, LifecycleOperation::destroyed);
    EXPECT_EQ(0u, interpreter.InstanceCount());
    for (const auto &root : roots) EXPECT_EQ(nullptr, root.Address);

    image[1].config.Value = 8;
    ASSERT_TRUE(load());
    EXPECT_EQ(3, LifecycleOperation::constructed);
    EXPECT_EQ(3, LifecycleOperation::initialized);
    EXPECT_EQ(3, LifecycleOperation::active);
    EXPECT_EQ(8, Operation<&interpreter>{roots[1].Address}.Execute<int>());
    interpreter.Clear();
    EXPECT_EQ(3, LifecycleOperation::destroyed);
    EXPECT_EQ(0, LifecycleOperation::active);
}

TEST(InterpreterTests, OverrideValidatesTheProposedConfigBeforeRebinding)
{
    struct Read : ConfiguredOperation<LifecycleConfig>
    {
        int Execute() const { return Configuration().Value; }
    };
    static Interpreter interpreter;
    static constexpr auto entry = Bind<Read>(1);
    const struct
    {
        Instruction instruction;
        LifecycleConfig config;
    } image{{1, 12}, {10}};
    Root root{{1, 0}};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), &entry, 1, &root, 1));
    Operation<&interpreter> read{root.Address};
    const LifecycleConfig good{42};
    const LifecycleConfig bad{-1};
    ASSERT_TRUE(interpreter.Override(root.Address, &good, sizeof(good)));
    EXPECT_FALSE(interpreter.Override(root.Address, &bad, sizeof(bad)));
    EXPECT_EQ(42, read.Execute<int>());
    interpreter.Clear();
}

TEST(InterpreterTests, EqualCountsCannotSwapInputsAndOutputs)
{
    struct Source { int Execute() { return 42; } };
    struct Sink { void Execute(int) {} };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(1), Bind<Source>(2), Bind<Sink>(3));
    const Instruction image[] = {{1, 24}, {2, 8}, {3, 8}};
    Root root{{1, 0}};
    EXPECT_FALSE(interpreter.Load(image + 2, 8, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(image, sizeof(image), entries.data(), entries.size(), &root, 1));
    root.Signature = {0, 1};
    EXPECT_FALSE(interpreter.Load(image + 1, 8, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(image, sizeof(image), entries.data(), entries.size(), &root, 1));
}

TEST(InterpreterTests, OverrideCannotChangeDirectionsOrOverflowTheArgumentLimit)
{
    struct Raw : ConfiguredOperation<uint32_t>
    {
        OperationSignature Signature() const
        {
            return Configuration() ? OperationSignature{0, Configuration()} : OperationSignature{1, 0};
        }
        void Execute(Variable **) {}
    };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Raw>(1), Bind<Operation_Condition<&interpreter>>(2));
    struct
    {
        Instruction condition;
        Instruction raw;
        uint32_t count;
    } image{{2, 20}, {1, 12}, 0};
    Root root{{1, 0}};
    ASSERT_TRUE(interpreter.Load(&image.raw, 12, entries.data(), entries.size(), &root, 1));
    const uint32_t one = 1;
    EXPECT_FALSE(interpreter.Override(root.Address, &one, sizeof(one)));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
    root.Signature = {0, 255};
    image.count = 255;
    ASSERT_TRUE(interpreter.Load(&image.raw, 12, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), entries.data(), entries.size(), &root, 1));
    image.count = 256;
    EXPECT_FALSE(interpreter.Load(&image.raw, 12, entries.data(), entries.size(), &root, 1));
}

TEST(InterpreterTests, PackagesPreserveConditionalReturnPosition)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    struct
    {
        Instruction package;
        Instruction condition;
        Instruction add;
        uint32_t ids[4];
    } image{{10000, 40}, {10023, 16}, {10010, 8}, {1, 0, 2, 3}};
    variables.Initialize(3);
    *variables.Get(1) = true;
    *variables.Get(2) = 7;
    *variables.Get(3) = 8;
    Root root{{1, 0}};
    auto load = [&] { return interpreter.Load(&image, sizeof(image), entries.data(), entries.size(), &root, 1); };
    ASSERT_TRUE(load());
    EXPECT_EQ(15, Operation<&interpreter>{root.Address}.Execute<int>());
    interpreter.Clear();
    image.ids[0] = 0;
    root.Signature = {1, 1};
    EXPECT_FALSE(load());
    root.Signature = {1, 1, 1};
    EXPECT_TRUE(load());
    interpreter.Clear();
    variables.Clear();
}

TEST(InterpreterTests, InitializationOnlyOperationsRunOnceWithoutAnInstance)
{
    static int count = 0;
    struct Setup
    {
        void Initialize() const { ++count; }
    };
    static Interpreter interpreter;
    static constexpr auto entry = Bind<Setup>(1);
    const Instruction instruction{entry.Id, 8};
    Root root{{1, 0}};
    count = 0;
    EXPECT_FALSE(interpreter.Load(&instruction, sizeof(instruction), &entry, 1, &root, 1));
    EXPECT_EQ(0, count);
    root.Signature = {};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), &entry, 1, &root, 1));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    Operation<&interpreter> setup{root.Address};
    setup.Execute();
    setup.Execute();
    EXPECT_EQ(1, count);
    interpreter.Clear();
}
