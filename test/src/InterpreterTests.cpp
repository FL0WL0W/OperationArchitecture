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

TEST(InterpreterTests, SquareRootAcceptsEveryScalarTypeInPlace)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    static constexpr uint32_t ids[] = {10024};
    const Instruction instruction{0, sizeof(Instruction)};
    Root root{{1, 1}};
    ASSERT_TRUE(interpreter.Load(&instruction, sizeof(instruction), {ids, 1}, entries.data(), entries.size(), &root, 1));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    Operation<&interpreter> squareRoot{root.Address};
    auto check = [&](Variable value, Variable expected) {
        Variable *args[] = {&value, &value};
        squareRoot.Execute(args);
        EXPECT_EQ(expected.Type, value.Type);
        EXPECT_DOUBLE_EQ(double(expected), double(value));
    };
    check(uint8_t{2}, std::sqrt(2.0f));
    check(int8_t{3}, std::sqrt(3.0f));
    check(uint16_t{625}, 25.0f);
    check(int16_t{361}, 19.0f);
    check(uint32_t{1000000}, 1000.0f);
    check(int32_t{4000000}, 2000.0f);
    check(uint64_t{UINT64_MAX}, std::sqrt(UINT64_MAX));
    check(int64_t{INT64_MAX}, std::sqrt(INT64_MAX));
    check(0.25f, 0.5f);
    check(6.25, 2.5);
    check(false, 0.0);
    check(true, 1.0);
    interpreter.Clear();
}

TEST(InterpreterTests, HysteresisKeepsIndependentStateInEachBoundOutput)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    InstructionImage image;
    const auto group = image.openGroup(2);
    image.package({1, 3, 4, 5}, [&] { image.leaf(10025); });
    image.package({2, 3, 4, 5}, [&] { image.leaf(10025); });
    image.close(group);

    variables.Initialize(5);
    Root root{};
    ASSERT_TRUE(interpreter.Load(image.words.data(), image.bytes(), image.operations(),
                                 entries.data(), entries.size(), &root, 1));
    EXPECT_EQ(0u, interpreter.InstanceCount());
    Operation<&interpreter> run{root.Address};
    *variables.Get(2) = true;
    *variables.Get(4) = uint8_t{90};
    *variables.Get(5) = uint8_t{95};
    auto sample = [&](float value, bool first, bool second) {
        *variables.Get(3) = value;
        run.Execute();
        ASSERT_EQ(BOOLEAN, variables.Get(1)->Type);
        ASSERT_EQ(BOOLEAN, variables.Get(2)->Type);
        EXPECT_EQ(first, bool(*variables.Get(1)));
        EXPECT_EQ(second, bool(*variables.Get(2)));
    };
    sample(93, false, true);
    sample(NAN, false, true);
    sample(95, true, true);
    sample(90.5f, true, true);
    sample(90, false, false);
    sample(94, false, false);
    *variables.Get(5) = 93.5f;
    sample(94, true, true);
    *variables.Get(4) = 92;
    sample(91, false, false);
    interpreter.Clear();
    variables.Clear();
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

TEST(InterpreterTests, DataOffsetsAreBytesAndEndIncludesPadding)
{
    struct Image
    {
        Instruction header;
        uint32_t count;
        uint16_t values[3];
        uint16_t padding;
    };
    const Image image{{0, sizeof(Image)}, 3, {1, 2, 3}, 0};
    EXPECT_EQ(&image.count, image.header.Data<uint32_t>());
    EXPECT_EQ(image.values, image.header.Data<uint16_t>(sizeof(image.count)));
    EXPECT_EQ(&image.padding + 1, image.header.End<uint16_t>());

    const Instruction empty{0, sizeof(Instruction)};
    EXPECT_EQ(empty.Data(), empty.End());
}

TEST(InterpreterTests, PackedHeadersCountWordsAndSupportLargeGroups)
{
    constexpr Instruction largest{4095, 4194300};
    static_assert(largest.Word == UINT32_MAX);
    static_assert(largest.Index() == 4095 && largest.Size() == 4194300);
    static_assert(Instruction{1, 8}.Word == 0x00100002);

    static Interpreter interpreter;
    static constexpr auto group = Bind<Operation_Group<&interpreter>>(10001);
    constexpr uint32_t count = 65536;
    std::vector<Instruction> image(2 + count * 2);
    image[1].Word = count;
    for (size_t i = 2; i < image.size(); i += 2)
        image[i] = {0, 8}; // Empty group with a zero count.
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
    struct
    {
        Instruction header;
        Operation_GroupConfig<&interpreter> config;
        Instruction first, second;
    } group{{0, 16}, {2}, {1, 4}, {1, 4}};
    Root root{{1, 2}};
    auto load = [&](OperationTable table) {
        return interpreter.Load(&group, sizeof(group), table, entries.data(), entries.size(), &root, 1);
    };
    EXPECT_FALSE(load({nullptr, 1}));
    EXPECT_FALSE(load({ids, 0}));
    EXPECT_FALSE(load({ids, SIZE_MAX}));
    const uint32_t duplicate[] = {UINT32_MAX, 3, 3};
    EXPECT_FALSE(load({duplicate, 3}));
    const uint32_t unsupported[] = {UINT32_MAX, 3, 42};
    EXPECT_FALSE(load({unsupported, 3}));
    group.second = {2, 4};
    EXPECT_FALSE(load({ids, 2}));
    group.second = {4095, 4};
    EXPECT_FALSE(load({ids, 2}));
    group.second = {1, 4};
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

TEST(InterpreterTests, ConfigReferenceAloneIsTemporaryAndOneByteOfStatePersists)
{
    struct Read
    {
        const uint32_t &_config;
        uint32_t Execute() const { return _config; }
    };
    struct Count
    {
        const uint32_t &_config;
        uint8_t calls = 0;
        uint32_t Execute() { return _config + ++calls; }
    };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Read>(1), Bind<Count>(2));
    static_assert(std::is_same_v<Binding::Config<Read>, uint32_t>);
    static_assert(std::is_same_v<decltype(Read::_config), const uint32_t &>);
    static_assert(!std::is_default_constructible_v<Read>);
    static_assert(!entries[0].Persistent && entries[1].Persistent);
    static_assert(entries[0].PayloadSize == sizeof(uint32_t));
    static constexpr uint32_t ids[] = {1, 2};
    const struct
    {
        Instruction header;
        uint32_t value;
    } image[] = {{{0, 8}, 10}, {{1, 8}, 20}};
    Root roots[] = {{{1, 0}}, {{1, 0}}};
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 2}, entries.data(), entries.size(), roots, 2));
    EXPECT_EQ(1u, interpreter.InstanceCount());
    Operation<&interpreter> read{roots[0].Address}, count{roots[1].Address};
    EXPECT_EQ(10u, read.Execute<uint32_t>());
    EXPECT_EQ(21u, count.Execute<uint32_t>());
    EXPECT_EQ(22u, count.Execute<uint32_t>());
    interpreter.Clear();
}

TEST(InterpreterTests, EmptyGroupRequiresAZeroCount)
{
    static Interpreter interpreter;
    static constexpr auto entry = Bind<Operation_Group<&interpreter>>(1);
    static_assert(entry.PayloadSize == sizeof(uint32_t) && !entry.Persistent);
    static_assert(!entry.Create && !entry.Destroy);
    const struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> config;
    } image{{0, 8}, {0}};
    Root root{};
    const Instruction missingCount{0, 4};
    EXPECT_FALSE(interpreter.Load(&missingCount, sizeof(missingCount), {&entry.Id, 1}, &entry, 1, &root, 1));
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {&entry.Id, 1}, &entry, 1, &root, 1));
    Operation<&interpreter> group{root.Address};
    EXPECT_EQ(OperationSignature{}, group.OperationSignature());
    group.Execute();
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
}

TEST(InterpreterTests, GroupsPackagesAndConditionsUseTheirRegisteredIdsAndVariableMaps)
{
    static Interpreter first;
    static Interpreter second;
    static VariableMap firstMap;
    static VariableMap secondMap;
    static_assert(std::is_same_v<Binding::Config<Operation_Group<&first>>, Operation_GroupConfig<&first>>);
    static_assert(!std::is_same_v<Operation_GroupConfig<&first>, Operation_GroupConfig<&second>>);
    static_assert(sizeof(Operation_GroupConfig<&first>) == sizeof(uint32_t));
    static_assert(sizeof(Operation_PackageConfig<&first>) == sizeof(uint32_t));
    static_assert(sizeof(Operation_ConditionConfig<&first>) == sizeof(Instruction));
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
        Operation_GroupConfig<&first> groupConfig;
        Instruction package;
        Operation_PackageConfig<&first> config;
        uint32_t ids[4];
        Instruction condition;
        Instruction add;
    } image{{0, 40}, {1}, {1, 32}, {4}, {1, 2, 3, 0}, {2, 8}, {3, 4}};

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

TEST(InterpreterTests, EveryPersistentRowIsReachableAfterAnyOtherLookup)
{
    struct Read
    {
        const uint32_t &_config;
        uint32_t Execute() const { return _config; }
    };
    struct Stateful : Read
    {
        uint32_t calls = 0;
        uint32_t Execute() { ++calls; return _config; }
    };
    struct Item
    {
        Instruction instruction;
        uint32_t value;
    };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Read>(1), Bind<Stateful>(2));
    static constexpr uint32_t ids[] = {1, 2};
    constexpr size_t count = 9;
    Item image[count];
    Root roots[count];
    for (uint32_t i = 0; i < count; ++i)
    {
        image[i] = {{static_cast<uint16_t>(i % 2), sizeof(Item)}, i};
        roots[i] = {{1, 0}};
    }
    ASSERT_TRUE(interpreter.Load(image, sizeof(image), {ids, 2}, entries.data(), entries.size(), roots, count));
    ASSERT_EQ(4u, interpreter.InstanceCount());
    auto read = [&](size_t i) {
        return Operation<&interpreter>{roots[i].Address}.Execute<uint32_t>();
    };
    for (size_t from = 0; from < count; ++from)
        for (size_t to = 0; to < count; ++to)
        {
            EXPECT_EQ(from, read(from));
            EXPECT_EQ(to, read(to));
        }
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
    const struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> config;
        Instruction first, invoke, second, callback;
    } image{{0, 20}, {3}, {1, 4}, {2, 4}, {1, 4}, {1, 4}};
    Root roots[] = {{{1, 0}}, {{1, 0}}};
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), roots, 2));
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
        bool Validate() const { return Value >= 0; }
    };

    struct LifecycleOperation
    {
        const LifecycleConfig &_config;

        static inline int constructed;
        static inline int destroyed;
        static inline int initialized;
        static inline int active;
        bool started = false;

        static inline int validated;
        static inline int expectedInstances;
        int *resource = nullptr;

        explicit LifecycleOperation(const LifecycleConfig &config, int *resource)
            : _config(config), resource(resource) { ++constructed; }
        static void *Create(StateArena &arena, const void *data)
        {
            auto *value = arena.Create<int>(42);
            return arena.Create<LifecycleOperation>(*static_cast<const LifecycleConfig *>(data), value);
        }
        bool Validate() const
        {
            ++validated;
            return resource && *resource == 42 && !started && !active &&
                (!expectedInstances || constructed == expectedInstances) && _config.Value != 13;
        }
        ~LifecycleOperation()
        {
            if (started) --active;
            ++destroyed;
        }

        bool Initialize()
        {
            ++initialized;
            if (!_config.Value) return false;
            started = true;
            ++active;
            return true;
        }

        int Execute() const { return started ? _config.Value : -1; }
    };
}

TEST(InterpreterTests, ValidatesAllRootsBeforeConstructionAndInitialization)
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
        LifecycleOperation::validated = 0;
        LifecycleOperation::destroyed = 0;
        LifecycleOperation::initialized = 0;
        return interpreter.Load(image, sizeof(image), {&entry.Id, 1}, &entry, 1, roots, 3);
    };

    LifecycleOperation::expectedInstances = 3;
    EXPECT_FALSE(load());
    EXPECT_EQ(0, LifecycleOperation::validated);
    EXPECT_EQ(0, LifecycleOperation::constructed);
    EXPECT_EQ(0, LifecycleOperation::initialized);
    EXPECT_EQ(LifecycleOperation::constructed, LifecycleOperation::destroyed);
    EXPECT_EQ(0u, interpreter.InstanceCount());

    image[1].config.Value = 13;
    EXPECT_FALSE(load());
    EXPECT_EQ(3, LifecycleOperation::constructed);
    EXPECT_EQ(2, LifecycleOperation::validated);
    EXPECT_EQ(0, LifecycleOperation::initialized);
    EXPECT_EQ(3, LifecycleOperation::destroyed);
    EXPECT_EQ(0u, interpreter.StateBytes());
    for (const auto &root : roots) EXPECT_EQ(nullptr, root.Address);

    image[1].config.Value = 0;
    EXPECT_FALSE(load());
    EXPECT_EQ(3, LifecycleOperation::validated);
    EXPECT_EQ(2, LifecycleOperation::initialized);
    EXPECT_EQ(0, LifecycleOperation::active);
    EXPECT_EQ(3, LifecycleOperation::destroyed);
    EXPECT_EQ(0u, interpreter.InstanceCount());
    for (const auto &root : roots) EXPECT_EQ(nullptr, root.Address);

    image[1].config.Value = 8;
    const bool loaded = load();
    LifecycleOperation::expectedInstances = 0;
    ASSERT_TRUE(loaded);
    EXPECT_EQ(3, LifecycleOperation::validated);
    EXPECT_EQ(3, LifecycleOperation::constructed);
    EXPECT_EQ(3, LifecycleOperation::initialized);
    EXPECT_EQ(3, LifecycleOperation::active);
    EXPECT_EQ(8, Operation<&interpreter>{roots[1].Address}.Execute<int>());
    interpreter.Clear();
    EXPECT_EQ(3, LifecycleOperation::destroyed);
    EXPECT_EQ(0, LifecycleOperation::active);
}

TEST(InterpreterTests, StatelessRuntimeChecksCoverNestedInstructionsBeforeSetup)
{
    static int limit, initializations;
    struct Read
    {
        const LifecycleConfig &_config;
        bool Validate() const { return _config.Value <= limit; }
        int Execute() const { return _config.Value; }
    };
    struct Setup { void Initialize() { ++initializations; } };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Operation_Group<&interpreter>>(1),
        Bind<Setup>(2), Bind<Read>(3));
    static_assert(!entries[2].Persistent);
    static constexpr uint32_t ids[] = {1, 2, 3};
    const struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> groupConfig;
        Instruction setup, read;
        LifecycleConfig config;
    } image{{0, 20}, {2}, {1, 4}, {2, 8}, {3}};
    Root root{{1, 0}};
    auto load = [&] {
        return interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1);
    };
    limit = 2;
    initializations = 0;
    EXPECT_FALSE(load());
    EXPECT_EQ(0, initializations);
    limit = 3;
    ASSERT_TRUE(load());
    EXPECT_EQ(1, initializations);
    EXPECT_EQ(3, Operation<&interpreter>{root.Address}.Execute<int>());
    EXPECT_EQ(0u, interpreter.InstanceCount());
    interpreter.Clear();
}

namespace
{
    template<const Interpreter *Owner>
    struct PrefixConfig
    {
        uint32_t Bytes;
        const Instruction *Source() const
        {
            return reinterpret_cast<const Instruction *>(reinterpret_cast<const uint8_t *>(this) + Bytes);
        }
        bool Validate(size_t size) const
        {
            if (Bytes < sizeof(*this) || Bytes > size) return false;
            const auto *op = Source();
            return Owner->Validate(op, {1, 0}) && Bytes + op->Size() == size;
        }
    };
    template<const Interpreter *Owner>
    struct PrefixedChild
    {
        const PrefixConfig<Owner> &_config;

        bool Initialize() { return Owner->Initialize(_config.Source()); }
        void Execute() const {}
    };
}

TEST(InterpreterTests, VariablePrefixIsCheckedBeforeLoadingTheOperation)
{
    static Interpreter interpreter;
    struct Read
    {
        const LifecycleConfig &_config;

        int Execute() const { return _config.Value; }
    };
    static constexpr auto entries = MakeOperations(Bind<PrefixedChild<&interpreter>>(1), Bind<Read>(2));
    static constexpr uint32_t ids[] = {1, 2};
    struct
    {
        Instruction parent;
        PrefixConfig<&interpreter> prefix;
        uint32_t data[2];
        Instruction child;
        LifecycleConfig value;
    } image{{0, 24}, {12}, {Instruction{1, 8}.Word, 10}, {1, 8}, {10}};
    Root root{};
    const auto load = [&] {
        return interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1);
    };

    ASSERT_TRUE(load());
    const auto *fake = reinterpret_cast<const Instruction *>(image.data);
    EXPECT_FALSE(interpreter.OperationSignature(fake).Valid());
    EXPECT_FALSE(interpreter.Initialize(fake));
    interpreter.Clear();

    // Too small for the config, unaligned, missing child, or outside the instruction.
    for (uint32_t bytes : {0u, 11u, 20u, UINT32_MAX})
    {
        image.prefix.Bytes = bytes;
        EXPECT_FALSE(load());
    }
    const Instruction truncated{0, 4};
    EXPECT_FALSE(interpreter.Load(&truncated, 4, {ids, 2}, entries.data(), entries.size(), &root, 1));
}

TEST(InterpreterTests, ParentControlsChildSignaturesDataAndInitializationOrder)
{
    static std::vector<int> order;
    static bool startParent;
    struct Source
    {
        void Initialize() { order.push_back(1); }
        int Execute() const { return 42; }
    };
    struct Sink
    {
        void Initialize() { order.push_back(3); }
        void Execute(int) {}
    };
    static Interpreter interpreter;
    struct ParentConfig
    {
        Instruction Source;

        const Instruction *SinkAddress() const
        {
            return reinterpret_cast<const Instruction *>(Source.End() + sizeof(uint32_t));
        }

        bool Validate(size_t size) const
        {
            if (!interpreter.Validate(&Source, {1, 0}) ||
                Source.Size() + sizeof(uint32_t) > size) return false;
            const Operation<&interpreter> sink{SinkAddress()};
            return sink.Validate({0, 1}) &&
                   Source.Size() + sizeof(uint32_t) + sink.Address->Size() == size;
        }
    };
    struct Parent
    {
        const ParentConfig &_config;

        OperationArchitecture::OperationSignature OperationSignature() const { return {}; }
        bool Initialize()
        {
            if (!interpreter.Initialize(&_config.Source)) return false;
            order.push_back(2);
            return startParent && interpreter.Initialize(_config.SinkAddress());
        }
        void Execute(Variable **) const {}
    };

    static constexpr auto entries = MakeOperations(Bind<Parent>(1), Bind<Source>(2), Bind<Sink>(3));
    static constexpr uint32_t ids[] = {1, 2, 3};
    // The data word resembles a valid instruction but must never be visited.
    Instruction image[] = {{0, 16}, {1, 4}, {1, 4}, {2, 4}};
    Root root{};
    auto load = [&] {
        order.clear();
        return interpreter.Load(image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1);
    };
    startParent = true;
    ASSERT_TRUE(load());
    EXPECT_EQ(order, (std::vector<int>{1, 2, 3}));

    startParent = false;
    EXPECT_FALSE(load());
    EXPECT_EQ(order, (std::vector<int>{1, 2}));
    EXPECT_EQ(nullptr, root.Address);

    startParent = true;
    image[3] = {1, 4};
    EXPECT_FALSE(load());
    EXPECT_TRUE(order.empty());
    image[3] = {2, 8};
    EXPECT_FALSE(load());
    EXPECT_TRUE(order.empty());
}

TEST(InterpreterTests, InitializationMustCoverEachValidatedInstructionExactlyOnce)
{
    static Interpreter interpreter;
    static unsigned repetitions;
    static unsigned starts;
    struct Setup { void Initialize() { ++starts; } };
    struct ParentConfig
    {
        Instruction Child;
        bool Validate() const { return interpreter.Validate(&Child); }
    };
    struct Parent
    {
        const ParentConfig &_config;

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            return interpreter.OperationSignature(&_config.Child);
        }
        bool Initialize()
        {
            const Operation<&interpreter> child{&_config.Child};
            for (unsigned i = 0; i < repetitions; ++i)
                if (!child.Initialize()) return false;
            return true;
        }
        void Execute(Variable **) const {}
    };
    static constexpr auto entries = MakeOperations(Bind<Parent>(1), Bind<Setup>(2));
    static constexpr uint32_t ids[] = {1, 2};
    const Instruction image[] = {{0, 8}, {1, 4}};
    Root root{};
    for (repetitions = 0; repetitions <= 2; ++repetitions)
    {
        starts = 0;
        EXPECT_EQ(repetitions == 1, interpreter.Load(image, sizeof(image), {ids, 2},
            entries.data(), entries.size(), &root, 1));
        const Operation<&interpreter> child{&image[1]};
        EXPECT_FALSE(child.Validate());
        EXPECT_EQ(repetitions == 1, child.OperationSignature().Valid());
        EXPECT_FALSE(child.Validate({}));
        EXPECT_EQ(repetitions == 1, child.Initialize());
        EXPECT_EQ(repetitions ? 1u : 0u, starts);
        interpreter.Clear();
    }
}

TEST(InterpreterTests, EqualCountsCannotSwapInputsAndOutputs)
{
    struct Source { int Execute() { return 42; } };
    struct Sink { void Execute(int) {} };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(
        Bind<Operation_Group<&interpreter>>(1), Bind<Source>(2), Bind<Sink>(3));
    static constexpr uint32_t ids[] = {1, 2, 3};
    const struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> config;
        Instruction source, sink;
    } image{{0, 16}, {2}, {1, 4}, {2, 4}};
    Root root{{1, 0}};
    EXPECT_FALSE(interpreter.Load(&image.sink, sizeof(Instruction), {ids, 3}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
    root.Signature = {0, 1};
    EXPECT_FALSE(interpreter.Load(&image.source, sizeof(Instruction), {ids, 3}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1));
}

TEST(InterpreterTests, SignatureQueriesDoNotRepeatValidationOrReadInvalidConfigs)
{
    static Interpreter interpreter;
    static unsigned validations, signatures;
    struct FrameConfig
    {
        uint32_t Inputs;
        bool Validate() const
        {
            ++validations;
            return Inputs != 0;
        }
    };
    struct Frame
    {
        const FrameConfig &_config;

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            ++signatures;
            return {0, _config.Inputs};
        }
        void Execute(Variable **) const {}
    };
    static constexpr auto entries = MakeOperations(Bind<Operation_Group<&interpreter>>(1), Bind<Frame>(2));
    static constexpr uint32_t ids[] = {1, 2};
    struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> groupConfig;
        Instruction frame;
        FrameConfig config;
    } image{{0, 16}, {1}, {1, 8}, {2}};
    Root root{{0, 2}};
    const Operation<&interpreter> group{&image.group};
    const Operation<&interpreter> frame{&image.frame};
    validations = signatures = 0;
    EXPECT_FALSE(group.OperationSignature().Valid());
    ASSERT_TRUE(interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1));
    EXPECT_EQ(1u, validations);
    EXPECT_EQ(1u, signatures);
    EXPECT_EQ(root.Signature, group.OperationSignature());
    EXPECT_EQ(root.Signature, frame.OperationSignature());
    EXPECT_EQ(1u, validations);
    EXPECT_EQ(3u, signatures);

    interpreter.Clear();
    image.config.Inputs = 0;
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1));
    EXPECT_EQ(2u, validations);
    EXPECT_EQ(3u, signatures);
    EXPECT_FALSE(frame.OperationSignature().Valid());
}

TEST(InterpreterTests, RejectsIncompatibleDirectionsAndOverflowOfTheArgumentLimit)
{
    struct RawConfig
    {
        uint32_t Count;
    };
    struct Raw
    {
        const RawConfig &_config;

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            using Signature = OperationArchitecture::OperationSignature;
            return _config.Count ? Signature{0, _config.Count} : Signature{1, 0};
        }
        void Execute(Variable **) {}
    };
    static Interpreter interpreter;
    static constexpr auto entries = MakeOperations(Bind<Raw>(1), Bind<Operation_Condition<&interpreter>>(2));
    struct
    {
        Instruction condition;
        Instruction raw;
        RawConfig config;
    } image{{1, 12}, {0, 8}, {0}};
    static constexpr uint32_t ids[] = {1, 2};
    Root root{{1, 0}};
    ASSERT_TRUE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
    interpreter.Clear();
    image.config.Count = 1;
    EXPECT_FALSE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
    root.Signature = {0, 255};
    image.config.Count = 255;
    ASSERT_TRUE(interpreter.Load(&image.raw, 8, {ids, 2}, entries.data(), entries.size(), &root, 1));
    EXPECT_FALSE(interpreter.Load(&image, sizeof(image), {ids, 2}, entries.data(), entries.size(), &root, 1));
    image.config.Count = 256;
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
        Operation_PackageConfig<&interpreter> config;
        uint32_t ids[3];
        Instruction add;
    } image{{0, 24}, {3}, {1, 1, 2}, {1, 4}};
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
        Operation_PackageConfig<&interpreter> config;
        uint32_t ids[4];
        Instruction condition;
        Instruction add;
    } image{{0, 32}, {4}, {1, 0, 2, 3}, {1, 8}, {2, 4}};
    static constexpr uint32_t ids[] = {10000, 10023, 10010};
    variables.Initialize(3);
    *variables.Get(1) = true;
    *variables.Get(2) = 7;
    *variables.Get(3) = 8;
    Root root{{1, 0}};
    auto load = [&] { return interpreter.Load(&image, sizeof(image), {ids, 3}, entries.data(), entries.size(), &root, 1); };
    ASSERT_TRUE(load());
    EXPECT_EQ(root.Signature, Operation<&interpreter>{root.Address}.OperationSignature());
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

    struct Accumulate
    {
        const AccumulateConfig &_config;

        float State = 0;
        float Execute(float input) { return State += input * _config.Gain; }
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

TEST(InterpreterTests, GroupWalkPreservesStateAcrossExecutions)
{
    alignas(std::max_align_t) static uint8_t storage[512];
    static Interpreter interpreter(storage, sizeof(storage));
    static VariableMap variables;
    static_assert(sizeof(Operation<&interpreter>) == sizeof(void *));
    static constexpr auto entries = CombineOperations(CoreOperations<&variables, &interpreter>,
        MakeOperations(Bind<Accumulate>(50001), Bind<Pair>(50002), Bind<Sink>(50003)));

    InstructionImage image;
    const auto root = image.openGroup(8);
    image.package({1}, [&] { image.constant(UINT8, uint8_t{1}); });
    image.package({2}, [&] { image.constant(FLOAT, 3.5f); });
    image.package({3, 1, 2}, [&] { image.leaf(10010); });
    image.package({4, 3}, [&] { image.leaf(10022, Operation_UnitConversionConfig{2, 1}); });
    image.package({5, 6, 4}, [&] { image.leaf(50002); });
    image.package({7, 8, 1}, [&] {
        const auto condition = image.open(10023);
        image.leaf(50001, AccumulateConfig{1});
        image.close(condition);
    });
    image.package({9, 1}, [&] { image.leaf(50001, AccumulateConfig{1}); });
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
    run.Execute();
    EXPECT_EQ(2u, interpreter.InstanceCount());
    EXPECT_EQ(stateBytes, interpreter.StateBytes());
    EXPECT_FLOAT_EQ(2, Sink::last);
    EXPECT_FLOAT_EQ(10, float(*variables.Get(4)));
    EXPECT_FLOAT_EQ(1, float(*variables.Get(8)));
    run.Execute();
    EXPECT_FLOAT_EQ(3, Sink::last);
    EXPECT_FLOAT_EQ(2, float(*variables.Get(8)));
    interpreter.Clear();
    variables.Clear();
}

TEST(InterpreterTests, RejectsTruncatedGroupsAndOutOfRangeVariableIds)
{
    static Interpreter interpreter;
    static VariableMap variables;
    constexpr auto &entries = CoreOperations<&variables, &interpreter>;
    InstructionImage image;
    const auto group = image.openGroup(1);
    const size_t package = image.words.size();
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
    image.words[package + 2] = 2; // First variable ID.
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
        deep.append(i * 2);
        deep.append(uint32_t(i > 1));
    }
    root.Signature = {};
    EXPECT_FALSE(load(deep));
    deep.words.erase(deep.words.begin(), deep.words.begin() + 2);
    ASSERT_TRUE(load(deep)); // Exactly 16 levels.
    interpreter.Clear();
}

TEST(InterpreterTests, FailedResourceConstructionReleasesEarlierInstances)
{
    static Interpreter interpreter;
    static constexpr auto resources = MakeOperations(
        BindResource<Resource>(1, 0, [](StateArena &arena, const void *) -> void * { return arena.Create<Resource>(); }),
        BindResource<Resource>(2, 0, [](StateArena &, const void *) -> void * { return nullptr; }),
        Bind<Operation_Group<&interpreter>>(10001));
    static constexpr uint32_t ids[] = {10001, 1, 2};
    const struct
    {
        Instruction group;
        Operation_GroupConfig<&interpreter> config;
        Instruction first, second;
    } failed{{0, 16}, {2}, {1, 4}, {2, 4}};
    Root root{};
    Resource::created = 0;
    EXPECT_FALSE(interpreter.Load(&failed, sizeof(failed), {ids, 3}, resources.data(), resources.size(), &root, 1));
    EXPECT_EQ(1, Resource::created);
    EXPECT_EQ(0, Resource::live);
    EXPECT_EQ(nullptr, root.Address);
    EXPECT_EQ(0u, interpreter.InstanceCount());
}

TEST(InterpreterTests, ExhaustionUnwindsEarlierInstancesAndAllowsRetry)
{
    alignas(std::max_align_t) uint8_t storage[256];
    Interpreter interpreter(storage, sizeof(storage));
    VariableMap variables;
    const auto entry = Bind<LifecycleOperation>(1);
    struct Item
    {
        Instruction header{0, sizeof(Item)};
        LifecycleConfig config{7};
    };
    const Item image[] = {{}, {}};
    Root roots[] = {{{1, 0}}, {{1, 0}}};
    auto load = [&](Interpreter &owner, size_t count) {
        return owner.Load(image, count * sizeof(Item), {&entry.Id, 1}, &entry, 1, roots, count, &variables, 1);
    };

    // Leave one byte too little for the second object, after both rows fit.
    ASSERT_TRUE(load(interpreter, 2));
    const size_t bytes = interpreter.StateBytes();
    interpreter.Clear();
    Interpreter small(storage, bytes - 1);
    LifecycleOperation::constructed = LifecycleOperation::destroyed = LifecycleOperation::initialized = 0;
    EXPECT_FALSE(load(small, 2));
    EXPECT_EQ(1, LifecycleOperation::constructed);
    EXPECT_EQ(1, LifecycleOperation::destroyed);
    EXPECT_EQ(0, LifecycleOperation::initialized);
    EXPECT_EQ(nullptr, roots[0].Address);
    EXPECT_EQ(nullptr, roots[1].Address);
    EXPECT_EQ(nullptr, variables.Get(1));
    EXPECT_EQ(0u, small.InstanceCount());
    EXPECT_EQ(0u, small.StateBytes());
    EXPECT_EQ(bytes - 1, small.StateCapacity());
    ASSERT_TRUE(load(small, 1));
    EXPECT_EQ(1, LifecycleOperation::active);
    small.Clear();
    EXPECT_EQ(0, LifecycleOperation::active);
    EXPECT_EQ(LifecycleOperation::constructed, LifecycleOperation::destroyed);
}

TEST(InterpreterTests, FixedStateFitsExactlyAndNeverWritesPastCapacity)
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
    for (size_t i = bytes - 1; i < sizeof(storage); ++i) EXPECT_EQ(0xa5, storage[i]);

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

TEST(InterpreterTests, ArenaRejectsSizeOverflowAndCanBeReset)
{
    StateArena arena;
    EXPECT_EQ(nullptr, arena.Array<uint64_t>(SIZE_MAX));
    EXPECT_FALSE(arena.Valid());
    EXPECT_EQ(nullptr, arena.Create<Resource>());
    arena.Reset();
    ASSERT_TRUE(arena.Valid());
    EXPECT_EQ(0u, arena.Bytes());
    auto *resource = arena.Create<Resource>();
    ASSERT_NE(nullptr, resource);
    EXPECT_EQ(sizeof(Resource), arena.Bytes());
    resource->~Resource();
}
