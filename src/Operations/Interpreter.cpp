#include "Operations/Interpreter.h"
#include <algorithm>

namespace OperationArchitecture
{
    namespace
    {
        // Bound recursive frames and the number of local Variable pointers.
        constexpr size_t MaxDepth = 16;
        const Instruction *At(const uint8_t *p) { return reinterpret_cast<const Instruction *>(p); }
        bool Before(const Instruction *a, const Instruction *b)
        {
            return reinterpret_cast<uintptr_t>(a) < reinterpret_cast<uintptr_t>(b);
        }

        // The config pass marks instruction headers, skipping all payload words.
        template<class F>
        bool ForEachInstruction(const uint8_t *begin, const uint8_t *bitmap, size_t bytes, F visit)
        {
            for (size_t i = 0; i < bytes; ++i)
                for (unsigned bits = bitmap[i]; bits; bits &= bits - 1)
                {
                    const size_t word = i * 8 + __builtin_ctz(bits);
                    if (!visit(At(begin + word * sizeof(Instruction)))) return false;
                }
            return true;
        }
    }

    bool Interpreter::LoadRegistry(const OperationEntry *entries, size_t count, OperationTable operations)
    {
        if (!operations.Ids || reinterpret_cast<uintptr_t>(operations.Ids) % alignof(uint32_t) ||
            !operations.Count || operations.Count > Instruction::MaxOperations || operations.Count > count) return false;
        for (size_t i = 0; i < count; ++i)
        {
            const auto &e = entries[i];
            if ((i && entries[i-1].Id >= e.Id) || !e.ValidateConfig || !e.OperationSignature || !e.Run ||
                (e.Persistent && (!e.Create || !e.Destroy)))
                return false;
        }
        _entries = entries;
        _entryCount = count;
        _operations = operations;

        // Resolve every table entry before constructing any instances.
        for (size_t i = 0; i < operations.Count; ++i)
        {
            const auto *entry = Find(i);
            if (!entry) return false;
            const auto *current = operations.Ids + i;
            if (std::find(operations.Ids, current, *current) != current) return false;
        }
        return true;
    }

    const OperationEntry *Interpreter::Find(uint32_t index) const
    {
        const uint32_t id = _operations.Ids[index];
        const auto *end = _entries + _entryCount;
        const auto *entry = std::lower_bound(_entries, end, id,
            [](const OperationEntry &e, uint32_t value) { return e.Id < value; });
        return entry != end && entry->Id == id ? entry : nullptr;
    }

    size_t Interpreter::LowerBound(const Instruction *key, size_t first, size_t last) const
    {
        if (first == last) return first;
        const auto *rows = _rows;
        return std::lower_bound(rows + first, rows + last, key,
            [](const InstanceRow &e, const Instruction *pc) { return Before(e.Key, pc); }) - rows;
    }

    void *Interpreter::VisitMiss(const Instruction *key, size_t next) const
    {
        size_t first = 0;
        size_t last = _count;
        if (next < _count && Before(_rows[next].Key, key))
            first = next + 1;
        else
        {
            // The gap between adjacent rows contains only stateless operations.
            if (!next || Before(_rows[next - 1].Key, key)) return nullptr;
            if (_rows[next - 1].Key == key) return _rows[next - 1].Value;

            // A new pass through the tune usually starts at or before row zero.
            last = Before(_rows[0].Key, key) ? next - 1 : 0;
        }

        const size_t index = LowerBound(key, first, last);
        const bool found = index < _count && _rows[index].Key == key;
        _cursor.store(found ? index + 1 : index, std::memory_order_relaxed);
        return found ? _rows[index].Value : nullptr;
    }

    bool Interpreter::IsBoundary(const Instruction *pc) const
    {
        if (!pc || !_boundaries || Before(pc, At(_begin)) || !Before(pc, At(_end)) ||
            reinterpret_cast<uintptr_t>(pc) % alignof(Instruction)) return false;
        const size_t word = (reinterpret_cast<const uint8_t *>(pc) - _begin) / sizeof(Instruction);
        return _boundaries[word / 8] & (1u << (word % 8));
    }

    bool Interpreter::Validate(const Instruction *pc) const
    {
        if (!_loading || _loading->Initializing || !pc) return false;
        auto &state = *_loading;
        const auto *start = reinterpret_cast<const uint8_t *>(pc);
        if (state.Depth >= MaxDepth || reinterpret_cast<uintptr_t>(pc) % alignof(Instruction) ||
            Before(pc, At(state.Next)) || !Before(pc, At(state.Limit))) return false;
        const size_t remaining = state.Limit - start;
        if (remaining < sizeof(Instruction) || !pc->Size() || pc->Size() > remaining ||
            pc->Index() >= _operations.Count) return false;

        const auto &entry = *Find(pc->Index());
        const size_t bytes = pc->Size() - sizeof(Instruction);
        if (entry.PayloadSize != SIZE_MAX && entry.PayloadSize > bytes) return false;

        // Each recursive call must advance within the current instruction.
        ++state.Instructions;
        const auto *limit = state.Limit;
        state.Limit = pc->End();
        state.Next = pc->Data();
        ++state.Depth;
        const bool valid = entry.ValidateConfig(*pc);
        --state.Depth;
        state.Next = pc->End();
        state.Limit = limit;
        if (!valid) return false;
        const size_t word = (start - _begin) / sizeof(Instruction);
        _boundaries[word / 8] |= 1u << (word % 8);
        if (entry.Persistent) ++state.Instances;
        return true;
    }

    OperationSignature Interpreter::OperationSignature(const Instruction *pc) const
    {
        if (!IsBoundary(pc)) return OperationArchitecture::OperationSignature::Invalid();
        return Find(pc->Index())->OperationSignature(*pc);
    }

    bool Interpreter::CreateInstances(size_t count, size_t bitmapBytes)
    {
        if (!count) return true;
        _rows = _arena.Array<InstanceRow>(count);
        if (!_rows) return false;

        return ForEachInstruction(_begin, _boundaries, bitmapBytes, [&](const Instruction *pc) {
            if (!_hasInstances[pc->Index()]) return true;
            const auto &entry = *Find(pc->Index());
            void *instance = entry.Create(_arena, pc->Data());
            if (!instance) return false;
            // Register immediately so Clear can unwind a partial load.
            _rows[_count++] = {pc, instance};
            return _arena.Valid();
        }) && _count == count;
    }

    bool Interpreter::ValidateOperations(size_t bitmapBytes) const
    {
        size_t row = 0;
        return ForEachInstruction(_begin, _boundaries, bitmapBytes, [&](const Instruction *pc) {
            const auto &entry = *Find(pc->Index());
            void *instance = entry.Persistent ? _rows[row++].Value : nullptr;
            return !entry.Validate || entry.Validate(*pc, instance);
        });
    }

    bool Interpreter::Initialize(const Instruction *pc) const
    {
        if (!IsBoundary(pc)) return false;
        if (_ready) return true; // An already loaded operation is initialized.
        if (!_loading || !_loading->Initializing) return false;
        auto &state = *_loading;
        if (state.Depth >= MaxDepth || Before(pc, At(state.Next)) || Before(At(state.Limit), pc->Next()))
            return false;
        const auto &entry = *Find(pc->Index());
        if (entry.Persistent && (state.Instances >= _count || _rows[state.Instances].Key != pc)) return false;
        void *instance = entry.Persistent ? _rows[state.Instances++].Value : nullptr;
        ++state.Instructions;
        const auto *limit = state.Limit;
        state.Limit = pc->End();
        state.Next = pc->Data();
        ++state.Depth;
        const bool ok = !entry.Initialize || entry.Initialize(*pc, instance);
        --state.Depth;
        state.Next = pc->End();
        state.Limit = limit;
        return ok;
    }

    bool Interpreter::Load(const void *data, size_t bytes, OperationTable operations,
                           const OperationEntry *entries, size_t count, Root *roots, size_t rootCount,
                           VariableMap *variables, uint32_t variableCount)
    {
        Clear();
        if (roots)
            for (size_t i = 0; i < rootCount; ++i) roots[i].Address = nullptr;
        if (!data || reinterpret_cast<uintptr_t>(data) % 4 || !entries || !count || !roots || !rootCount)
            return false;
        if (!bytes || bytes % sizeof(Instruction) || (!variables && variableCount) || !_arena.Valid() ||
            reinterpret_cast<uintptr_t>(_arena.Storage()) % alignof(std::max_align_t)) return false;
        if (!LoadRegistry(entries, count, operations)) { Clear(); return false; }
        _begin = static_cast<const uint8_t *>(data);
        _end = _begin + bytes;

        // Make variables and instruction boundaries available to every
        // validator, including nested packages and signature checks.
        if (variables)
        {
            _variables = variables;
            auto *values = _arena.Array<Variable>(variableCount);
            if (!_arena.Valid()) { Clear(); return false; }
            variables->Bind(values, variableCount);
        }
        const size_t bitmapBytes = (bytes / sizeof(Instruction) + 7) / 8;
        _runs = _arena.Array<Run>(operations.Count);
        _hasInstances = _arena.Array<bool>(operations.Count);
        _boundaries = _arena.Array<uint8_t>(bitmapBytes);
        if (!_arena.Valid()) { Clear(); return false; }
        for (size_t i = 0; i < operations.Count; ++i)
        {
            const auto &entry = *Find(i);
            _runs[i] = entry.Run;
            _hasInstances[i] = entry.Persistent;
        }

        LoadState state{_begin, _end};
        _loading = &state;
        for (size_t i = 0; i < rootCount; ++i)
            if (!Validate(At(state.Next), roots[i].Signature)) { Clear(); return false; }
        const size_t instructions = state.Instructions;
        _loading = nullptr;
        if (state.Next != _end || !CreateInstances(state.Instances, bitmapBytes) ||
            !ValidateOperations(bitmapBytes))
        {
            Clear();
            return false;
        }

        state = {_begin, _end, true};
        _loading = &state;
        for (size_t i = 0; i < rootCount; ++i)
            if (!Initialize(At(state.Next))) { Clear(); return false; }
        if (state.Instructions != instructions || state.Instances != _count || state.Next != _end)
        {
            Clear();
            return false;
        }
        _loading = nullptr;
        auto p = _begin;
        for (size_t i = 0; i < rootCount; ++i)
        {
            roots[i].Address = At(p);
            p = At(p)->End();
        }
        _ready = true;
        return true;
    }

    void Interpreter::Clear()
    {
        _loading = nullptr;
        // The tune is still readable while parents cancel scheduled children.
        for (size_t i = 0; i < _count; ++i)
        {
            const auto &row = _rows[i];
            if (row.Value) Find(row.Key->Index())->Destroy(row.Value);
        }
        _ready = false;
        if (_variables) _variables->Clear();
        _variables = nullptr;
        _rows = nullptr;
        _runs = nullptr;
        _hasInstances = nullptr;
        _boundaries = nullptr;
        _arena.Reset();
        _operations = {};
        _count = _entryCount = 0;
        _cursor.store(0, std::memory_order_relaxed);
        _begin = _end = nullptr;
        _entries = nullptr;
    }
}
