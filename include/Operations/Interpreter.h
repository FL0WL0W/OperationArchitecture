#pragma once

#include "Data.h"
#include "VariableMap.h"
#include "StateArena.h"
#include "Operations/OperationSignature.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace OperationArchitecture
{
    // All instructions live in one immutable, word-aligned tune. Size includes
    // this header, all additional data and final word padding.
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

        template<class T = uint8_t>
        const T *Data(size_t byteOffset = 0) const
        {
            return OperationArchitecture::Data<T>(this, byteOffset);
        }

        template<class T = uint8_t>
        const T *End() const
        {
            return reinterpret_cast<const T *>(reinterpret_cast<const uint8_t *>(this) + Size());
        }

        const Instruction *Next() const { return End<Instruction>(); }
    };
    static_assert(sizeof(Instruction) == 4);

    class Interpreter;

    struct OperationEntry
    {
        uint32_t Id;
        bool (*ValidateConfig)(const Instruction &header);
        OperationArchitecture::OperationSignature (*OperationSignature)(const Instruction &header);
        void (*Run)(const Instruction &instruction, void *instance, Variable **args);
        void *(*Create)(StateArena &, const void *config) = nullptr;
        void (*Destroy)(void *instance) = nullptr;
        bool Persistent = false;
        size_t PayloadSize = SIZE_MAX;
        bool (*Validate)(const Instruction &, void *instance) = nullptr;
        bool (*Initialize)(const Instruction &, void *instance) = nullptr;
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
        // Stop all readers before Load or Clear.
        bool Load(const void *data, size_t bytes, OperationTable operations,
                  const OperationEntry *entries, size_t count, Root *roots, size_t rootCount,
                  VariableMap *variables = nullptr, uint32_t variableCount = 0);
        // Validate advances the load cursor. Reading a signature never does.
        [[nodiscard]] bool Validate(const Instruction *pc) const;
        [[nodiscard]] OperationArchitecture::OperationSignature OperationSignature(const Instruction *pc) const;
        [[nodiscard]] bool Validate(const Instruction *pc, OperationArchitecture::OperationSignature expected) const
        {
            return expected.Valid() && Validate(pc) && OperationSignature(pc) == expected;
        }
        [[nodiscard]] bool Initialize(const Instruction *pc) const;

        // Instruction indices are local to the loaded tune.
        bool IsOperation(const Instruction *pc, uint32_t id) const
        {
            return pc && pc->Index() < _operations.Count && _operations.Ids[pc->Index()] == id;
        }

        void Clear();
        ~Interpreter() { Clear(); }
        // Supply max_align_t-aligned storage that outlives the interpreter.
        // Without board storage, allocate stable blocks on demand.
        Interpreter() = default;
        Interpreter(void *storage, size_t capacity) : _arena(storage, capacity) {}
        Interpreter(const Interpreter &) = delete;
        Interpreter &operator=(const Interpreter &) = delete;

        // Variables, dispatch table, instruction bitmap, objects, auxiliary arrays and rows.
        // Excludes transient callbacks.
        size_t StateBytes() const { return _arena.Bytes(); }
        size_t StateCapacity() const { return _arena.Capacity(); }
        size_t InstanceCount() const { return _count; }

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

        // Only valid during Load.
        struct LoadState
        {
            const uint8_t *Next;
            const uint8_t *Limit;
            bool Initializing = false;
            size_t Depth = 0;
            size_t Instructions = 0;
            size_t Instances = 0;
        };
        LoadState *_loading = nullptr;
        uint8_t *_boundaries = nullptr;
        bool IsBoundary(const Instruction *pc) const;

        const OperationEntry *_entries = nullptr;
        size_t _entryCount = 0;
        OperationTable _operations{};
        using Run = decltype(OperationEntry::Run);
        Run *_runs = nullptr;
        // Indexed like _runs. Only persistent operations need a lookup.
        bool *_hasInstances = nullptr;
        StateArena _arena;
        VariableMap *_variables = nullptr;
        const uint8_t *_begin = nullptr;
        const uint8_t *_end = nullptr;
        InstanceRow *_rows = nullptr;
        size_t _count = 0;
        static_assert(std::atomic<size_t>::is_always_lock_free, "Instance lookup must be lock-free in interrupts");
        mutable std::atomic<size_t> _cursor{0};
        bool _ready = false;

        bool CreateInstances(size_t count, size_t bitmapBytes);
        bool ValidateOperations(size_t bitmapBytes) const;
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
    };
}
