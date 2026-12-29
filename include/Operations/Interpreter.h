#pragma once

#include "VariableMap.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace OperationArchitecture
{
    // All instructions live in one immutable, word-aligned tune. Size includes
    // this header, the payload, any children and final word padding.
    struct Instruction
    {
        uint32_t Id;
        uint32_t Size;

        const uint8_t *Data() const { return reinterpret_cast<const uint8_t *>(this + 1); }
        const uint8_t *End() const { return reinterpret_cast<const uint8_t *>(this) + Size; }
        const Instruction *Child(size_t offset = 0) const
        {
            return reinterpret_cast<const Instruction *>(Data() + offset);
        }
    };
    static_assert(sizeof(Instruction) == 8);

    class Interpreter;

    // A scheduled invocation always starts a separate walk. It never holds a
    // pointer into the movable instance index or owns the referenced child.
    struct OperationReference
    {
        const Interpreter *Owner;
        const Instruction *Address;

        void Invoke(Variable **args = nullptr) const;
        template<class T> void Send(T value) const
        {
            Variable input(value);
            Variable *args[] = { &input };
            Invoke(args);
        }
        template<class T> T Read() const
        {
            Variable result;
            Variable *args[] = { &result };
            Invoke(args);
            return result;
        }
    };

    struct OperationEntry
    {
        // A normal operation may consume a single embedded child following
        // its fixed payload. Forward means it passes its entire frame through.
        static constexpr int None = -1;
        static constexpr int Forward = -2;
        uint32_t Id;
        int (*Check)(const void *config, size_t bytes); // slot count, or -1
        void (*Run)(const void *config, void *instance, Variable **args);
        void *(*Create)(const void *config, OperationReference child) = nullptr;
        void (*Destroy)(void *instance) = nullptr;
        bool Persistent = false;
        int ChildSlots = None;
        size_t PayloadSize = SIZE_MAX;
        void (*Rebind)(void *, const void *) = nullptr;
        void (*Initialize)(const void *) = nullptr;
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

    struct Root
    {
        size_t Slots;
        const Instruction *Address = nullptr;
    };

    class Interpreter
    {
    public:
        static constexpr uint32_t Package = 10000;
        static constexpr uint32_t Group = 10001;
        static constexpr uint32_t Condition = 10023;

        // The tune, registration table and variables must outlive this load.
        // Stop all readers before Load, Clear or changing a calibration.
        bool Load(const void *data, size_t bytes, const OperationEntry *entries, size_t count,
                  VariableMap &variables, Root *roots, size_t rootCount);
        void Clear();
        ~Interpreter() { Clear(); }
        Interpreter() = default;
        Interpreter(const Interpreter &) = delete;
        Interpreter &operator=(const Interpreter &) = delete;

        size_t InstanceCount() const { return _count; }
        // Borrow a validated, same-layout RAM configuration until reset/clear.
        bool Override(const Instruction *key, const void *config, size_t bytes);
        bool Reset(const Instruction *key);

    private:
        friend struct OperationReference;
        struct InstanceRow
        {
            const Instruction *Key;
            void *Value;
        };
        static_assert(sizeof(InstanceRow) == 2 * sizeof(void *));
        using Cursor = size_t;

        const OperationEntry *_entries = nullptr;
        size_t _entryCount = 0;
        VariableMap *_variables = nullptr;
        const uint8_t *_begin = nullptr;
        const uint8_t *_end = nullptr;
        std::unique_ptr<InstanceRow[]> _rows;
        size_t _count = 0;
        size_t _capacity = 0;
        bool _ready = false;

        const OperationEntry *Find(uint32_t id) const;
        size_t LowerBound(const Instruction *key, size_t first = 0) const;
        void *Visit(Cursor &next, const Instruction *key) const;
        void Run(const Instruction *pc, Variable **args, Cursor &next) const;
        int Inspect(const Instruction *pc, const uint8_t *limit, size_t depth, size_t &instances) const;
        bool Construct(const Instruction *pc);
        const OperationEntry *Calibration(const Instruction *key) const;
    };
}
