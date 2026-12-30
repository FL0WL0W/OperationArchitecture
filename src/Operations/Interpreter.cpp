#include "Operations/Interpreter.h"
#include <algorithm>
#include <new>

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
    }

    bool Interpreter::LoadRegistry(const OperationEntry *entries, size_t count, OperationTable operations)
    {
        if (!operations.Ids || reinterpret_cast<uintptr_t>(operations.Ids) % alignof(uint32_t) ||
            !operations.Count || operations.Count > Instruction::MaxOperations || operations.Count > count) return false;
        for (size_t i = 0; i < count; ++i)
        {
            const auto &e = entries[i];
            if ((i && entries[i-1].Id >= e.Id) || !e.Validate || !e.Run ||
                ((e.Persistent || e.Rebind) && (!e.Create || !e.Destroy)) ||
                (e.Children != ChildLayout::None && (e.Rebind || e.PayloadSize == SIZE_MAX)))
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

    // Check each payload boundary before measuring the state it describes.
    bool Interpreter::Inspect(const Instruction *pc, const uint8_t *limit, size_t depth,
                              size_t &instances, StateArena &layout) const
    {
        const auto *start = reinterpret_cast<const uint8_t *>(pc);
        const size_t remaining = limit - start;
        if (depth >= MaxDepth || remaining < sizeof(Instruction)) return false;
        if (!pc->Size() || pc->Size() > remaining || pc->Index() >= _operations.Count) return false;
        const auto *entry = Find(pc->Index());
        const size_t bytes = pc->Size() - sizeof(Instruction);
        if (entry->Children == ChildLayout::None)
        {
            if (entry->PayloadSize != SIZE_MAX && entry->PayloadSize != bytes) return false;
        }
        else
        {
            if (entry->PayloadSize > bytes || entry->PayloadSize % 4) return false;
            auto p = pc->Data() + entry->PayloadSize;
            if (entry->Children == ChildLayout::Sequence)
            {
                for (; p < pc->End(); p = At(p)->End())
                    if (!Inspect(At(p), pc->End(), depth + 1, instances, layout)) return false;
            }
            else
            {
                if (!Inspect(At(p), pc->End(), depth + 1, instances, layout)) return false;
                if (entry->Children == ChildLayout::Single && At(p)->End() != pc->End()) return false;
            }
        }
        // Match Construct's child-first allocation order. A measuring arena
        // records sizes and alignment without invoking any constructors.
        if (entry->Persistent)
        {
            ++instances;
            entry->Create(layout, pc->Data());
        }
        return layout.Valid();
    }

    // Reserve rows in flash order. Validate children first so the parent knows
    // how many variables it must supply. No hardware has been initialized yet.
    OperationSignature Interpreter::Construct(const Instruction *pc, StateArena &arena)
    {
        const auto &entry = *Find(pc->Index());
        InstanceRow *row = nullptr;
        if (entry.Persistent)
        {
            _hasInstances[pc->Index()] = true;
            row = &_rows[_count++];
            *row = {pc, nullptr};
        }
        OperationSignature required;
        if (entry.Children != ChildLayout::None)
        {
            const auto *end = entry.ChildrenEnd(*pc);
            for (auto p = pc->Data() + entry.PayloadSize; p < end; p = At(p)->End())
            {
                required = required.Merge(Construct(At(p), arena));
                if (!required.Valid()) return required;
            }
        }
        if (row)
        {
            row->Value = entry.Create(arena, pc->Data());
            if (!row->Value) return OperationSignature::Invalid();
        }
        const size_t bytes = entry.Children == ChildLayout::None ? pc->Size() - sizeof(Instruction) : entry.PayloadSize;
        return entry.Validate({pc->Data(), bytes, row ? row->Value : nullptr, required, pc});
    }

    bool Interpreter::Initialize(const Instruction *pc, size_t &next)
    {
        const auto &entry = *Find(pc->Index());
        void *instance = entry.Persistent ? _rows[next++].Value : nullptr;
        if (entry.Children != ChildLayout::None)
        {
            const auto *end = entry.ChildrenEnd(*pc);
            for (auto p = pc->Data() + entry.PayloadSize; p < end; p = At(p)->End())
                if (!Initialize(At(p), next)) return false;
        }
        return !entry.Initialize || entry.Initialize(pc->Data(), instance);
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
        if ((!variables && variableCount) || (!_storage && _storageBytes) ||
            reinterpret_cast<uintptr_t>(_storage) % alignof(std::max_align_t)) return false;
        if (!LoadRegistry(entries, count, operations)) { Clear(); return false; }
        _begin = static_cast<const uint8_t *>(data);
        _end = _begin + bytes;
        StateArena layout;
        layout.Array<Variable>(variableCount);
        layout.Array<Run>(operations.Count);
        layout.Array<bool>(operations.Count);
        size_t instances = 0;
        auto p = _begin;
        for (size_t i = 0; i < rootCount; ++i)
        {
            if (!Inspect(At(p), _end, 0, instances, layout)) { Clear(); return false; }
            p = At(p)->End();
        }
        if (p != _end) { Clear(); return false; }
        const size_t objectsEnd = layout.Bytes();
        layout.Array<InstanceRow>(instances);
        if (!layout.Valid() || (_storage && layout.Bytes() > _storageBytes)) { Clear(); return false; }
        _stateBytes = layout.Bytes();
        if (!_storage)
        {
            _owned.reset(new (std::nothrow) uint8_t[_stateBytes]);
            if (!_owned) { Clear(); return false; }
        }

        void *storage = _storage ? _storage : _owned.get();
        StateArena arena(storage, objectsEnd);
        _variables = variables;
        if (variables) variables->Bind(arena.Array<Variable>(variableCount), variableCount);
        _runs = arena.Array<Run>(operations.Count);
        _hasInstances = arena.Array<bool>(operations.Count);
        for (size_t i = 0; i < operations.Count; ++i) _runs[i] = Find(i)->Run;

        // Rows are filled in instruction order while objects are constructed
        // child first. Keep the rows at the end of the same allocation.
        if (instances)
        {
            auto *end = static_cast<uint8_t *>(storage) + _stateBytes;
            _rows = ::new (end - instances * sizeof(InstanceRow)) InstanceRow[instances];
            _capacity = instances;
        }
        p = _begin;
        for (size_t i = 0; i < rootCount; ++i)
        {
            const auto signature = Construct(At(p), arena);
            if (!signature.Valid() || signature != roots[i].Signature) { Clear(); return false; }
            p = At(p)->End();
        }
        if (!arena.Valid() || arena.Bytes() != objectsEnd) { Clear(); return false; }
        size_t next = 0;
        for (p = _begin; p < _end; p = At(p)->End())
            if (!Initialize(At(p), next)) { Clear(); return false; }
        p = _begin;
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
        _overrideRows.reset();
        _owned.reset();
        _stateBytes = 0;
        _operations = {};
        _count = _capacity = _entryCount = 0;
        _cursor.store(0, std::memory_order_relaxed);
        _begin = _end = nullptr;
        _entries = nullptr;
    }

    // Cold path. Verify the key is an actual instruction boundary, including
    // inside packages and scheduled children, without retaining a second index.
    const OperationEntry *Interpreter::Calibration(const Instruction *key) const
    {
        if (!_ready || !key) return nullptr;
        auto p = _begin;
        auto end = _end;
        while (p < end)
        {
            const auto *pc = At(p);
            if (Before(key, pc)) return nullptr;
            if (!Before(key, At(pc->End()))) { p = pc->End(); continue; }
            const auto *entry = Find(pc->Index());
            if (pc == key) return entry->Rebind ? entry : nullptr;
            if (entry->Children == ChildLayout::None) return nullptr;
            p = pc->Data() + entry->PayloadSize;
            end = entry->ChildrenEnd(*pc);
        }
        return nullptr;
    }

    bool Interpreter::Override(const Instruction *key, const void *data, size_t bytes)
    {
        const auto *entry = Calibration(key);
        if (!entry || !data || reinterpret_cast<uintptr_t>(data) % 4 ||
            bytes != key->Size() - sizeof(Instruction)) return false;
        const auto signature = entry->Validate({data, bytes});
        if (!signature.Valid() || signature != entry->Validate({key->Data(), bytes})) return false;
        const size_t i = LowerBound(key, 0, _count);
        if (i < _count && _rows[i].Key == key)
        {
            entry->Rebind(_rows[i].Value, data);
            return true;
        }
        if (_count == _capacity)
        {
            std::unique_ptr<InstanceRow[]> rows(new (std::nothrow) InstanceRow[_count + 1]);
            if (!rows) return false;
            for (size_t j = 0; j < _count; ++j) rows[j] = _rows[j];
            _overrideRows.swap(rows);
            _rows = _overrideRows.get();
            ++_capacity;
        }
        // Optional live overrides have independent lifetimes. They never
        // relocate the arena or the objects captured by callbacks.
        StateArena unused;
        void *value = entry->Create(unused, data);
        if (!value) return false;
        for (size_t j = _count; j > i; --j) _rows[j] = _rows[j-1];
        _rows[i] = {key, value};
        ++_count;
        _hasInstances[key->Index()] = true;
        _cursor.store(0, std::memory_order_relaxed);
        return true;
    }

    bool Interpreter::Reset(const Instruction *key)
    {
        const auto *entry = Calibration(key);
        if (!entry) return false;
        const size_t i = LowerBound(key, 0, _count);
        if (i == _count || _rows[i].Key != key) return true;
        if (entry->Persistent) entry->Rebind(_rows[i].Value, key->Data());
        else
        {
            entry->Destroy(_rows[i].Value);
            for (size_t j = i + 1; j < _count; ++j) _rows[j-1] = _rows[j];
            --_count;
            // Another instruction with this index may still have an override.
            const auto index = key->Index();
            _hasInstances[index] = std::any_of(_rows, _rows + _count,
                [index](const InstanceRow &row) { return row.Key->Index() == index; });
            _cursor.store(0, std::memory_order_relaxed);
        }
        return true;
    }
}
