#include "gtest/gtest.h"
#include "Operations/OperationRegistry.h"
#include "InstructionImage.h"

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
    const Instruction instruction{0, 4};
    Root root{{1, 1}};
    EXPECT_FALSE(interpreter.Load(&instruction, sizeof(instruction), {&entry.Id, 1}, &entry, 1, &root, 1));
    root.Signature = {1, 2};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), {&entry.Id, 1}, &entry, 1, &root, 1));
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
    static constexpr uint32_t ids[] = {10010, 10011};
    const Instruction config[] = {{0, 4}, {1, 4}};
    Root roots[] = {{{1, 2}}, {{1, 2}}};
    ASSERT_TRUE(interpreter.Load(config, sizeof(config), {ids, 2}, entries.data(), entries.size(), roots, 2));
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
    const Instruction first{0, 4};
    for (uint32_t id : {0u, 2u, 5u, UINT32_MAX - 1})
    {
        EXPECT_FALSE(interpreter.Load(&first, sizeof(first), {&id, 1}, entries.data(), entries.size(), &root, 1));
        EXPECT_EQ(nullptr, root.Address);
    }

    static constexpr uint32_t ids[] = {4, UINT32_MAX, 3, 1};
    const Instruction image[] = {{3, 4}, {2, 4}, {0, 4}, {1, 4}};
    Root roots[] = {{{1, 2}}, {{1, 2}}, {{1, 2}}, {{1, 2}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 4}, entries.data(), entries.size(), roots, 4));
    const int expected[] = {7, 3, 10, 7};
    for (size_t i = 0; i < 4; ++i)
        EXPECT_EQ(expected[i], Operation<&interpreter>{roots[i].Address}.Execute<int>(5, 2));

    static constexpr auto replacement = Bind<Operation_Subtract>(1);
    ASSERT_TRUE(interpreter.Load(&first, sizeof(first), {&replacement.Id, 1}, &replacement, 1, &root, 1));
    EXPECT_EQ(3, Operation<&interpreter>{root.Address}.Execute<int>(5, 2));
    interpreter.Clear();
}

TEST(InterpreterTests, PackedHeadersCountWordsAndSupportLargeGroups)
{
    constexpr Instruction largest{4095, 4194300};
    static_assert(largest.Word == UINT32_MAX);
    static_assert(largest.Index() == 4095 && largest.Size() == 4194300);
    static_assert(Instruction{1, 8}.Word == 0x00100002);

    static Interpreter interpreter;
    static constexpr auto group = Bind<Operation_Group<&interpreter>>(10001);
    std::vector<Instruction> image(65537, Instruction{0, 4});
    const auto bytes = static_cast<uint32_t>(image.size() * sizeof(Instruction));
    image[0] = {0, bytes};
    Root root{};
    ASSERT_TRUE(interpreter.Load(image.data(), bytes, {&group.Id, 1}, &group, 1, &root, 1));
    EXPECT_EQ(image.data() + image.size(), root.Address->Next());
    interpreter.Clear();
}

TEST(InterpreterTests, RejectsInvalidOperationTablesAndNestedIndices)
{
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Add>(1), Bind<Operation_Subtract>(2),
        Bind<Operation_Multiply>(3), Bind<Operation_Group<&interpreter>>(UINT32_MAX));
    static constexpr uint32_t ids[] = {UINT32_MAX, 3};
    Instruction group[] = {{0, 12}, {1, 4}, {1, 4}};
    Root root{{1, 2}};
    auto load = [&](OperationTable table) {
        return interpreter.Load(group, sizeof(group), table, entries.data(), entries.size(), &root, 1);
    };
    EXPECT_FALSE(load({nullptr, 1}));
    EXPECT_FALSE(load({ids, 0}));
    EXPECT_FALSE(load({ids, SIZE_MAX}));
    const uint32_t duplicate[] = {UINT32_MAX, 3, 3};
    EXPECT_FALSE(load({duplicate, 3}));
    const uint32_t unsupported[] = {UINT32_MAX, 3, 42};
    EXPECT_FALSE(load({unsupported, 3}));
    group[2] = {2, 4};
    EXPECT_FALSE(load({ids, 2}));
    group[2] = {4095, 4};
    EXPECT_FALSE(load({ids, 2}));
    group[2] = {1, 4};
    ASSERT_TRUE(load({ids, 2}));
    Variable result = 5;
    Variable factor = 2;
    Variable *args[] = {&result, &result, &factor};
    Operation<&interpreter>{root.Address}.Execute(args);
    EXPECT_EQ(20, int(result));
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
    const Instruction instruction{0, 4};
    Root root{{3, 3}};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), {&entry.Id, 1}, &entry, 1, &root, 1));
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
    } image{{0, 32}, {1, 28}, {2, 8}, {3, 4}, {1, 2, 3, 0}};

    static constexpr uint32_t ids[] = {2, 1, 3, 4};
    firstMap.Initialize(3);
    secondMap.Initialize(3);
    *firstMap.Get(1) = true;
    *firstMap.Get(3) = 10;
    *secondMap.Get(1) = false;
    *secondMap.Get(2) = 7;
    *secondMap.Get(3) = 20;
    Root root{{0, 1}};
    ASSERT_TRUE(first.Load(&image, sizeof(image), {ids, 4}, a.data(), a.size(), &root, 1));
    ASSERT_TRUE(second.Load(&image, sizeof(image), {ids, 4}, b.data(), b.size(), &root, 1));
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
        image[i] = {{0, sizeof(Item)}, i};
        roots[i] = {{1, 0}};
        overrides[i] = i + 100;
    }
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {&entry.Id, 1}, &entry, 1, roots, count));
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
    // Re-enable lookup after the last override was removed, including row zero.
    ASSERT_TRUE(interpreter.Override(roots[0].Address, &overrides[0], sizeof(uint32_t)));
    EXPECT_EQ(overrides[0], read(0));
    EXPECT_EQ(1u, read(1));
    ASSERT_TRUE(interpreter.Reset(roots[0].Address));
    EXPECT_EQ(0u, read(0));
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
    static constexpr uint32_t ids[] = {1, 2, 3};
    const Instruction image[] = {{0, 16}, {1, 4}, {2, 4}, {1, 4}, {1, 4}};
    Root roots[] = {{{1, 0}}, {{1, 0}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 3}, entries.data(), entries.size(), roots, 2));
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
        Instruction instruction{0, 8};
        LifecycleConfig config;
    };
    Item image[] = {{{0, 8}, {7}}, {{0, 8}, {-1}}, {{0, 8}, {9}}};
    Root roots[] = {{{1, 0}}, {{1, 0}}, {{1, 0}}};
    auto load = [&] {
        LifecycleOperation::constructed = 0;
        LifecycleOperation::destroyed = 0;
        LifecycleOperation::initialized = 0;
        return interpreter.Load(image, sizeof(image), {&entry.Id, 1}, &entry, 1, roots, 3);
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
    } image{{0, 8}, {10}};
    Root root{{1, 0}};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {&entry.Id, 1}, &entry, 1, &root, 1));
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
    static constexpr uint32_t ids[] = {1, 2, 3};
    const Instruction image[] = {{0, 12}, {1, 4}, {2, 4}};
    Root root{{1, 0}};
    EXPECT_FALSE(interpreter.Load(image + 2, sizeof(Instruction), {ids, 3}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
    root.Signature = {0, 1};
    EXPECT_FALSE(interpreter.Load(image + 1, sizeof(Instruction), {ids, 3}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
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
    } image{{1, 12}, {0, 8}, 0};
    static constexpr uint32_t ids[] = {1, 2};
    Root root{{1, 0}};
    ASSERT_TRUE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
    const uint32_t one = 1;
    EXPECT_FALSE(interpreter.Override(root.Address, &one, sizeof(one)));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
    root.Signature = {0, 255};
    image.count = 255;
    ASSERT_TRUE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1));
    image.count = 256;
    EXPECT_FALSE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
}

TEST(InterpreterTests, PackagesUseValidatedIdsAndRequireArgumentsForZeroIds)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    struct
    {
        Instruction package;
        Instruction add;
        uint32_t ids[3];
    } image{{0, 20}, {1, 4}, {1, 1, 2}};
    static constexpr uint32_t ids[] = {10000, 10010};
    variables.Initialize(2);
    *variables.Get(1) = 3;
    *variables.Get(2) = 5;
    Root root{};
    auto load = [&] { return interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1); };
    ASSERT_TRUE(load());
    Operation<&interpreter>{root.Address}.Execute();
    EXPECT_EQ(8, int(*variables.Get(1)));
    interpreter.Clear();

    image.ids[2] = 0;
    EXPECT_FALSE(load());
    root.Signature = {0, 1};
    ASSERT_TRUE(load());
    Operation<&interpreter>{root.Address}.Execute(7);
    EXPECT_EQ(15, int(*variables.Get(1)));
    interpreter.Clear();
    variables.Clear();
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
    } image{{0, 28}, {1, 8}, {2, 4}, {1, 0, 2, 3}};
    static constexpr uint32_t ids[] = {10000, 10023, 10010};
    variables.Initialize(3);
    *variables.Get(1) = true;
    *variables.Get(2) = 7;
    *variables.Get(3) = 8;
    Root root{{1, 0}};
    auto load = [&] { return interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1); };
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
    const Instruction instruction{0, 4};
    Root root{{1, 0}};
    count = 0;
    EXPECT_FALSE(interpreter.Load(&instruction, sizeof(instruction), {&entry.Id, 1}, &entry, 1, &root, 1));
    EXPECT_EQ(0, count);
    root.Signature = {};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), {&entry.Id, 1}, &entry, 1, &root, 1));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    Operation<&interpreter> setup{root.Address};
    setup.Execute();
    setup.Execute();
    EXPECT_EQ(1, count);
    interpreter.Clear();
}

namespace
{
    struct AccumulateConfig
    {
        float Gain;
    };

    struct Accumulate : ConfiguredOperation<AccumulateConfig>
    {
        float State = 0;
        float Execute(float input) { return State += input * Configuration().Gain; }
    };
    struct Pair
    {
        std::tuple<float, bool> Execute(float input) const { return {input + 1, input > 0}; }
    };
    struct Sink
    {
        inline static float last = 0;
        void Execute(float x) { last = x; }
    };
    static_assert(!Binding::Persistent<Pair>);
    static_assert(!Binding::Persistent<Operation_2AxisTable>);
    static_assert(Binding::Persistent<Accumulate>);
    static_assert(sizeof(Instance<Operation_UnitConversion>) == sizeof(void *));
    struct Resource
    {
        inline static int live = 0;
        inline static int created = 0;
        Resource() { ++live; ++created; }
        ~Resource() { --live; }
        void Execute() {}
    };
}

TEST(InterpreterTests, GroupWalkPreservesStateAcrossOverridesAndResets)
{
    alignas(std::max_align_t) static uint8_t storage[512];
    static Interpreter interpreter(storage, sizeof(storage));
    static VariableMap variables;
    static_assert(sizeof(Operation<&interpreter>) == sizeof(void *));
    static constexpr auto entries = CombineOperations(CoreOperations<&variables, &interpreter>,
        MakeOperations(Bind<Accumulate>(50001), Bind<Pair>(50002), Bind<Sink>(50003)));

    InstructionImage image;
    const auto root = image.open(10001);
    size_t convert;
    size_t state;
    image.package({1}, [&] { image.constant(UINT8, uint8_t{1}); });
    image.package({2}, [&] { image.constant(FLOAT, 3.5f); });
    image.package({3, 1, 2}, [&] { image.leaf(10010); });
    image.package({4, 3}, [&] { convert = image.leaf(10022, Operation_UnitConversionConfig{2, 1}); });
    image.package({5, 6, 4}, [&] { image.leaf(50002); });
    image.package({7, 8, 1}, [&] {
        const auto condition = image.open(10023);
        image.leaf(50001, AccumulateConfig{1});
        image.close(condition);
    });
    image.package({9, 1}, [&] { state = image.leaf(50001, AccumulateConfig{1}); });
    image.package({9}, [&] { image.leaf(50003); });
    image.close(root);

    variables.Initialize(9);
    Root program{};
    ASSERT_TRUE(interpreter.Load(image.words.data(), image.bytes(), image.operations(), entries.data(), entries.size(), &program, 1));
    const size_t stateBytes = interpreter.StateBytes();
    Operation<&interpreter> run{program.Address};
    run.Execute();
    EXPECT_EQ(2u, interpreter.InstanceCount());
    EXPECT_FLOAT_EQ(1, Sink::last);
    EXPECT_FLOAT_EQ(4.5f, float(*variables.Get(3)));
    EXPECT_FLOAT_EQ(11, float(*variables.Get(5)));
    EXPECT_TRUE(bool(*variables.Get(6)));
    EXPECT_EQ(VOID, variables.Get(8)->Type);

    *variables.Get(7) = true;
    Operation_UnitConversionConfig ram{4, 2};
    AccumulateConfig gain{3};
    EXPECT_FALSE(interpreter.Override(image.at(convert + 1), &ram, sizeof(ram)));
    EXPECT_FALSE(interpreter.Override(image.at(convert), &ram, 4));
    ASSERT_TRUE(interpreter.Override(image.at(convert), &ram, sizeof(ram)));
    ASSERT_TRUE(interpreter.Override(image.at(convert), &ram, sizeof(ram)));
    ASSERT_TRUE(interpreter.Override(image.at(state), &gain, sizeof(gain)));
    run.Execute();
    EXPECT_EQ(3u, interpreter.InstanceCount());
    EXPECT_EQ(stateBytes, interpreter.StateBytes());
    EXPECT_FLOAT_EQ(4, Sink::last);
    EXPECT_FLOAT_EQ(20, float(*variables.Get(4)));
    EXPECT_FLOAT_EQ(1, float(*variables.Get(8)));

    ASSERT_TRUE(interpreter.Reset(image.at(convert)));
    ASSERT_TRUE(interpreter.Reset(image.at(state)));
    run.Execute();
    EXPECT_EQ(2u, interpreter.InstanceCount());
    EXPECT_FLOAT_EQ(5, Sink::last);
    EXPECT_FLOAT_EQ(10, float(*variables.Get(4)));
    interpreter.Clear();
    EXPECT_FALSE(interpreter.Reset(image.at(convert)));
    variables.Clear();
}

TEST(InterpreterTests, RejectsTruncatedGroupsAndOutOfRangeVariableIds)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    InstructionImage image;
    const auto group = image.open(10001);
    image.package({1}, [&] { image.constant(UINT8, uint8_t{1}); });
    image.close(group);
    variables.Initialize(1);
    Root root{};
    auto load = [&](size_t bytes) {
        return interpreter.Load(image.words.data(), bytes, image.operations(), entries.data(), entries.size(), &root, 1);
    };
    ASSERT_TRUE(load(image.bytes()));
    for (size_t bytes = 0; bytes < image.bytes(); ++bytes)
        EXPECT_FALSE(load(bytes)) << bytes;
    image.words.back() = 2;
    EXPECT_FALSE(load(image.bytes()));
    variables.Clear();
}

TEST(InterpreterTests, RejectsInvalidInstructionsAndExcessiveNesting)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    Root root{{1, 0}};
    auto load = [&](const InstructionImage &image) {
        return interpreter.Load(image.words.data(), image.bytes(), image.operations(), entries.data(), entries.size(), &root, 1);
    };
    for (auto id : {0U, 99999U})
        EXPECT_FALSE(load({{1}, {id}}));
    for (auto words : {0U, 2U, 65536U, Instruction::MaxWords})
        EXPECT_FALSE(load({{words}, {10001}}));

    InstructionImage malformed;
    malformed.leaf(10002, std::array<uint8_t, 4>{255, 255, FLOAT, 0});
    EXPECT_FALSE(load(malformed));
    EXPECT_FALSE(load({{4, 0, 0, 0}, {10004}}));
    EXPECT_FALSE(load({{2, Instruction{1, 4}.Word}, {10000, 10010}}));
    EXPECT_FALSE(load({{2, Instruction{1, 4}.Word}, {10023, 10010}}));

    InstructionImage deep;
    deep.operationIds = {10001};
    for (uint32_t i = 17; i; --i)
    {
        deep.append(i);
    }
    root.Signature = {};
    EXPECT_FALSE(load(deep));
}

TEST(InterpreterTests, FailedResourceConstructionReleasesEarlierInstances)
{
    static Interpreter interpreter;
    static constexpr auto resources = MakeOperations(
        BindResource<Resource>(1, 0, [](StateArena &arena, const void *) -> void * { return arena.Create<Resource>(); }),
        BindResource<Resource>(2, 0, [](StateArena &, const void *) -> void * { return nullptr; }),
        Bind<Operation_Group<&interpreter>>(10001));
    static constexpr uint32_t ids[] = {10001, 1, 2};
    const Instruction failed[] = {{0, 12}, {1, 4}, {2, 4}};
    Root root{};
    Resource::created = 0;
    EXPECT_FALSE(interpreter.Load(failed, sizeof(failed), {ids, 3}, resources.data(), resources.size(), &root, 1));
    EXPECT_EQ(1, Resource::created);
    EXPECT_EQ(0, Resource::live);
    EXPECT_EQ(nullptr, root.Address);
    EXPECT_EQ(0u, interpreter.InstanceCount());
}

TEST(InterpreterTests, FixedStateFitsExactlyAndRejectsOverflowBeforeConstruction)
{
    constexpr auto entry = Bind<LifecycleOperation>(1);
    const struct
    {
        Instruction instruction{0, 8};
        LifecycleConfig config{7};
    } image;
    VariableMap variables;
    Root root{{1, 0}};
    auto load = [&](Interpreter &interpreter, uint32_t count = 2) {
        return interpreter.Load(&image, sizeof(image), {&entry.Id, 1}, &entry, 1, &root, 1, &variables, count);
    };

    Interpreter dynamic;
    ASSERT_TRUE(load(dynamic));
    const size_t bytes = dynamic.StateBytes();
    EXPECT_EQ(bytes, dynamic.StateCapacity());
    dynamic.Clear();
    ASSERT_EQ(0, LifecycleOperation::active);

    alignas(std::max_align_t) uint8_t storage[256];
    ASSERT_LT(bytes, sizeof(storage));
    std::memset(storage, 0xa5, sizeof(storage));
    Interpreter small(storage, bytes - 1);
    LifecycleOperation::constructed = LifecycleOperation::initialized = 0;
    EXPECT_FALSE(load(small));
    EXPECT_FALSE(load(small, UINT32_MAX));
    EXPECT_EQ(nullptr, root.Address);
    EXPECT_EQ(nullptr, variables.Get(1));
    EXPECT_EQ(0u, small.StateBytes());
    EXPECT_EQ(0, LifecycleOperation::constructed);
    EXPECT_EQ(0, LifecycleOperation::initialized);
    for (auto byte : storage) EXPECT_EQ(0xa5, byte);

    Interpreter exact(storage, bytes);
    for (int i = 0; i < 3; ++i)
    {
        ASSERT_TRUE(load(exact));
        EXPECT_EQ(bytes, exact.StateBytes());
        EXPECT_EQ(storage, reinterpret_cast<uint8_t *>(variables.Get(1)));
        EXPECT_EQ(VOID, variables.Get(2)->Type);
        struct Large { uint8_t data[64]; };
        *variables.Get(2) = Large{};
        EXPECT_EQ(1, LifecycleOperation::active);
    }
    exact.Clear();
    EXPECT_EQ(0, LifecycleOperation::active);
    EXPECT_EQ(nullptr, variables.Get(1));
    EXPECT_EQ(0u, exact.StateBytes());
    EXPECT_EQ(bytes, exact.StateCapacity());
    EXPECT_EQ(0xa5, storage[bytes]);
}

TEST(InterpreterTests, ArenaAlignsMixedInstancesAndPreservesTheirAddresses)
{
    struct Byte
    {
        uint8_t value = 0;
        void Execute() { ++value; }
    };
    static const void *address;
    struct alignas(std::max_align_t) Aligned
    {
        unsigned calls = 0;
        unsigned Execute() { address = this; return ++calls; }
    };
    alignas(std::max_align_t) static uint8_t storage[512];
    static Interpreter interpreter(storage, sizeof(storage));
    static constexpr auto entries = MakeOperations(Bind<Byte>(1), Bind<Aligned>(2));
    static constexpr uint32_t ids[] = {1, 2};
    const Instruction image[] = {{0, 4}, {1, 4}};
    Root roots[] = {{{}}, {{1, 0}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 2}, entries.data(), entries.size(), roots, 2));
    Operation<&interpreter> operation{roots[1].Address};
    EXPECT_EQ(1u, operation.Execute<unsigned>());
    const auto first = reinterpret_cast<uintptr_t>(address);
    EXPECT_EQ(0u, first % alignof(Aligned));
    EXPECT_LT(first - reinterpret_cast<uintptr_t>(storage), interpreter.StateBytes());
    EXPECT_EQ(2u, operation.Execute<unsigned>());
    EXPECT_EQ(first, reinterpret_cast<uintptr_t>(address));
    interpreter.Clear();
}

TEST(InterpreterTests, ArenaRejectsSizeOverflowAndDoesNotConstructDuringMeasurement)
{
    StateArena layout;
    Resource::created = 0;
    EXPECT_EQ(nullptr, layout.Create<Resource>());
    EXPECT_EQ(0, Resource::created);
    EXPECT_EQ(sizeof(Resource), layout.Bytes());
    EXPECT_EQ(nullptr, layout.Array<uint64_t>(SIZE_MAX));
    EXPECT_FALSE(layout.Valid());
}
