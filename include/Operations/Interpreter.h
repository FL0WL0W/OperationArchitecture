#pragma once

#include "VariableMap.h"
#include "StateArena.h"
#include "Operations/OperationSignature.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace OperationArchitecture
{
    // All instructions live in one immutable, word-aligned tune. Size includes
    // this header, the payload, any children and final word padding.
    struct Instruction
    {
        // The high 12 bits select the operation. The low 20 count 4-byte words.
        static constexpr uint32_t IndexBits = 12;
        static constexpr uint32_t SizeBits = 32 - IndexBits;
        static constexpr uint32_t MaxOperations = 1u << IndexBits;
        static constexpr uint32_t MaxWords = (1u << SizeBits) - 1;
        uint32_t Word;

        Instruction() = default;
        constexpr Instruction(uint16_t index, uint32_t bytes)
            : Word((uint32_t{index} << SizeBits) | (bytes / 4)) {}

        constexpr uint16_t Index() const { return Word >> SizeBits; }
        constexpr uint32_t Size() const { return (Word & MaxWords) * 4; }

        const uint8_t *Data() const { return reinterpret_cast<const uint8_t *>(this + 1); }
        const uint8_t *End() const { return reinterpret_cast<const uint8_t *>(this) + Size(); }
        const Instruction *Next() const { return reinterpret_cast<const Instruction *>(End()); }
        const Instruction *Child(size_t offset = 0) const
        {
            return reinterpret_cast<const Instruction *>(Data() + offset);
        }
    };
    static_assert(sizeof(Instruction) == 4);

    enum class ChildLayout : uint8_t { None, Single, Sequence, SingleWithTrailingData };

    struct Validation
    {
        const void *Data;
        size_t Bytes;
        void *Instance = nullptr;
        OperationSignature ChildSignature{};
        const Instruction *Header = nullptr;
    };

    struct OperationEntry
    {
        // A normal operation may consume a single embedded child following
        // its fixed payload. Forward means it passes its entire frame through.
        struct Forward {};
        uint32_t Id;
        OperationSignature (*Validate)(const Validation &);
        void (*Run)(const Instruction &instruction, void *instance, Variable **args);
        void *(*Create)(StateArena &, const void *config) = nullptr;
        void (*Destroy)(void *instance) = nullptr;
        bool Persistent = false;
        ChildLayout Children = ChildLayout::None;
        size_t PayloadSize = SIZE_MAX;
        void (*Rebind)(void *, const void *) = nullptr;
        bool (*Initialize)(const void *config, void *instance) = nullptr;

        const uint8_t *ChildrenEnd(const Instruction &instruction) const
        {
            return Children == ChildLayout::Sequence ? instruction.End() : instruction.Child(PayloadSize)->End();
        }
    };

    template<size_t... N>
    constexpr auto CombineOperations(const std::array<OperationEntry, N>&... tables)
    {
        std::array<OperationEntry, (N + ...)> result{};
        size_t index = 0;
        auto append = [&](const auto &table) {
            for (auto entry : table) result[index++] = entry;
        };
        (append(tables), ...);
        return result;
    }

    // The tune owns this table. Instruction indices are zero-based.
    struct OperationTable
    {
        const uint32_t *Ids;
        size_t Count;
    };

    struct Root
    {
        OperationSignature Signature;
        const Instruction *Address = nullptr;
    };

    class Interpreter
    {
    public:
        // Instructions, operation IDs, registration table and any variable map
        // must remain valid until Clear.
        // Stop all readers before Load, Clear or changing a calibration.
        bool Load(const void *data, size_t bytes, OperationTable operations,
                  const OperationEntry *entries, size_t count, Root *roots, size_t rootCount,
                  VariableMap *variables = nullptr, uint32_t variableCount = 0);
        // For parents that need a particular child configuration as well
        // as its call signature. Indices are local to the loaded tune.
        bool IsOperation(const Instruction *pc, uint32_t id) const
        {
            return pc && pc->Index() < _operations.Count && _operations.Ids[pc->Index()] == id;
        }

        void Clear();
        ~Interpreter() { Clear(); }
        // Supply max_align_t-aligned storage that outlives the interpreter.
        // Without board storage, allocate one exact-sized block per load.
        Interpreter() = default;
        Interpreter(void *storage, size_t capacity) : _storage(storage), _storageBytes(capacity) {}
        Interpreter(const Interpreter &) = delete;
        Interpreter &operator=(const Interpreter &) = delete;

        // Variables, dispatch table, operation objects, auxiliary arrays and rows.
        // Excludes transient callbacks and live overrides.
        size_t StateBytes() const { return _stateBytes; }
        size_t StateCapacity() const { return _storage ? _storageBytes : _stateBytes; }
        size_t InstanceCount() const { return _count; }
        // Borrow a validated, same-layout RAM configuration until reset/clear.
        bool Override(const Instruction *key, const void *config, size_t bytes);
        bool Reset(const Instruction *key);

    private:
        template<const Interpreter *Owner> friend struct Operation;
        void Execute(const Instruction *pc, Variable **args) const
        {
            if (!pc || !_ready) return;
            const auto index = pc->Index();
            if (index >= _operations.Count) return;
            _runs[index](*pc, _hasInstances[index] ? Visit(pc) : nullptr, args);
        }

        struct InstanceRow
        {
            const Instruction *Key;
            void *Value;
        };
        static_assert(sizeof(InstanceRow) == 2 * sizeof(void *));

        const OperationEntry *_entries = nullptr;
        size_t _entryCount = 0;
        OperationTable _operations{};
        using Run = decltype(OperationEntry::Run);
        Run *_runs = nullptr;
        // Indexed like _runs. A live override can give a stateless operation an instance.
        bool *_hasInstances = nullptr;
        void *_storage = nullptr;
        size_t _storageBytes = 0;
        size_t _stateBytes = 0;
        std::unique_ptr<uint8_t[]> _owned;
        VariableMap *_variables = nullptr;
        const uint8_t *_begin = nullptr;
        const uint8_t *_end = nullptr;
        InstanceRow *_rows = nullptr;
        std::unique_ptr<InstanceRow[]> _overrideRows;
        size_t _count = 0;
        size_t _capacity = 0;
        static_assert(std::atomic<size_t>::is_always_lock_free, "Instance lookup must be lock-free in interrupts");
        mutable std::atomic<size_t> _cursor{0};
        bool _ready = false;

        bool LoadRegistry(const OperationEntry *entries, size_t count, OperationTable operations);
        const OperationEntry *Find(uint32_t index) const;
        size_t LowerBound(const Instruction *key, size_t first, size_t last) const;
        [[gnu::always_inline]] void *Visit(const Instruction *key) const
        {
            // An interrupt can move the cursor. Use one snapshot for both paths.
            const size_t next = _cursor.load(std::memory_order_relaxed);
            if (next < _count && _rows[next].Key == key)
            {
                _cursor.store(next + 1, std::memory_order_relaxed);
                return _rows[next].Value;
            }
            return VisitMiss(key, next);
        }
        [[gnu::noinline]] void *VisitMiss(const Instruction *key, size_t next) const;
        bool Inspect(const Instruction *pc, const uint8_t *limit, size_t depth,
                     size_t &instances, StateArena &layout) const;
        OperationSignature Construct(const Instruction *pc, StateArena &arena);
        bool Initialize(const Instruction *pc, size_t &next);
        const OperationEntry *Calibration(const Instruction *key) const;
    };
}
