#include "Operations/Interpreter.h"
#include <algorithm>
#include <new>

namespace OperationArchitecture
{
    namespace
    {
        // Bound recursive frames and the number of local Variable pointers.
        constexpr size_t MaxDepth = 16;
        constexpr size_t MaxVariableCount = 255;
        const Instruction *At(const uint8_t *p) { return reinterpret_cast<const Instruction *>(p); }
        bool Before(const Instruction *a, const Instruction *b)
        {
            return reinterpret_cast<uintptr_t>(a) < reinterpret_cast<uintptr_t>(b);
        }
    }

    bool Interpreter::LoadRegistry(const OperationEntry *entries, size_t count)
    {
        size_t ranges = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const auto &e = entries[i];
            if ((i && entries[i-1].Id >= e.Id) || !e.Validate || !e.Run ||
                ((e.Persistent || e.Rebind) && (!e.Create || !e.Destroy)) ||
                (e.Children != ChildLayout::None && (e.Rebind || e.PayloadSize == SIZE_MAX)))
                return false;
            if (!i || entries[i-1].Id + 1 != e.Id) ++ranges;
        }

        // Only execution needs RAM dispatch. Keep lifecycle metadata in flash.
        _runs.reset(new (std::nothrow) Run[count]);
        _ranges.reset(new (std::nothrow) IdRange[ranges]);
        if (!_runs || !_ranges) return false;
        for (size_t i = 0; i < count; ++i)
        {
            const uint32_t id = entries[i].Id;
            if (!i || entries[i-1].Id + 1 != id)
                _ranges[_rangeCount++] = {id, id, i};
            else
                _ranges[_rangeCount-1].Last = id;
            _runs[i] = entries[i].Run;
        }
        _entries = entries;
        return true;
    }

    size_t Interpreter::FindIndex(uint32_t id) const
    {
        const auto *first = _ranges.get();
        const auto *end = first + _rangeCount;
        const auto *range = std::lower_bound(first, end, id,
            [](const IdRange &r, uint32_t value) { return r.Last < value; });
        if (range == end || id < range->First) return SIZE_MAX;
        return range->Index + (id - range->First);
    }

    const OperationEntry *Interpreter::Find(uint32_t id) const
    {
        const size_t index = FindIndex(id);
        return index == SIZE_MAX ? nullptr : &_entries[index];
    }

    size_t Interpreter::LowerBound(const Instruction *key, size_t first, size_t last) const
    {
        if (first == last) return first;
        const auto *rows = _rows.get();
        return std::lower_bound(rows + first, rows + last, key,
            [](const InstanceRow &e, const Instruction *pc) { return Before(e.Key, pc); }) - rows;
    }

    void *Interpreter::Visit(const Instruction *key) const
    {
        if (!_count) return nullptr;

        // Take one snapshot. An interrupt can move the hint at any point,
        // but the sorted rows stay fixed until all readers have stopped.
        const size_t next = _cursor.load(std::memory_order_relaxed);
        if (next < _count && _rows[next].Key == key)
        {
            _cursor.store(next + 1, std::memory_order_relaxed);
            return _rows[next].Value;
        }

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

    // Check every boundary before constructing any operation or following its config.
    bool Interpreter::Inspect(const Instruction *pc, const uint8_t *limit, size_t depth, size_t &instances) const
    {
        const auto *start = reinterpret_cast<const uint8_t *>(pc);
        const size_t remaining = limit - start;
        if (depth >= MaxDepth || remaining < sizeof(Instruction) || pc->Size < sizeof(Instruction)
            || pc->Size > remaining || pc->Size % 4) return false;

        const auto *entry = Find(pc->Id);
        if (!entry) return false;
        instances += entry->Persistent;
        const size_t bytes = pc->Size - sizeof(Instruction);
        if (entry->Children == ChildLayout::None)
            return entry->PayloadSize == SIZE_MAX || entry->PayloadSize == bytes;
        if (entry->PayloadSize > bytes || entry->PayloadSize % 4) return false;

        auto p = pc->Data() + entry->PayloadSize;
        if (entry->Children != ChildLayout::Sequence)
        {
            if (!Inspect(At(p), pc->End(), depth + 1, instances)) return false;
            return entry->Children == ChildLayout::SingleWithTrailingData || At(p)->End() == pc->End();
        }
        for (; p < pc->End(); p = At(p)->End())
            if (!Inspect(At(p), pc->End(), depth + 1, instances)) return false;
        return true;
    }

    // Reserve rows in flash order. Validate children first so the parent knows
    // how many variables it must supply. No hardware has been initialized yet.
    int Interpreter::Construct(const Instruction *pc)
    {
        const auto &entry = *Find(pc->Id);
        InstanceRow *row = nullptr;
        if (entry.Persistent)
        {
            row = &_rows[_count++];
            *row = {pc, nullptr};
        }
        size_t required = 0;
        if (entry.Children != ChildLayout::None)
        {
            const auto *end = entry.ChildrenEnd(*pc);
            for (auto p = pc->Data() + entry.PayloadSize; p < end; p = At(p)->End())
            {
                const int count = Construct(At(p));
                if (count < 0) return -1;
                required = std::max(required, size_t(count));
            }
        }
        if (row)
        {
            row->Value = entry.Create(pc->Data());
            if (!row->Value) return -1;
        }
        const size_t bytes = entry.Children == ChildLayout::None ? pc->Size - sizeof(Instruction) : entry.PayloadSize;
        const int count = entry.Validate({pc->Data(), bytes, row ? row->Value : nullptr, required, pc});
        return count >= 0 && size_t(count) <= MaxVariableCount ? count : -1;
    }

    bool Interpreter::Initialize(const Instruction *pc, size_t &next)
    {
        const auto &entry = *Find(pc->Id);
        void *instance = entry.Persistent ? _rows[next++].Value : nullptr;
        if (entry.Children != ChildLayout::None)
        {
            const auto *end = entry.ChildrenEnd(*pc);
            for (auto p = pc->Data() + entry.PayloadSize; p < end; p = At(p)->End())
                if (!Initialize(At(p), next)) return false;
        }
        return !entry.Initialize || entry.Initialize(pc->Data(), instance);
    }

    bool Interpreter::Load(const void *data, size_t bytes, const OperationEntry *entries, size_t count,
                           Root *roots, size_t rootCount)
    {
        Clear();
        if (roots)
            for (size_t i = 0; i < rootCount; ++i) roots[i].Address = nullptr;
        if (!data || reinterpret_cast<uintptr_t>(data) % 4 || !entries || !count || !roots || !rootCount)
            return false;
        if (!LoadRegistry(entries, count)) { Clear(); return false; }
        _begin = static_cast<const uint8_t *>(data);
        _end = _begin + bytes;
        auto p = _begin;
        size_t instances = 0;
        for (size_t i = 0; i < rootCount; ++i)
        {
            if (!Inspect(At(p), _end, 0, instances)) { Clear(); return false; }
            p = At(p)->End();
        }
        if (p != _end) { Clear(); return false; }
        if (instances)
        {
            _rows.reset(new (std::nothrow) InstanceRow[instances]);
            if (!_rows) { Clear(); return false; }
            _capacity = instances;
        }
        p = _begin;
        for (size_t i = 0; i < rootCount; ++i)
        {
            const int count = Construct(At(p));
            if (count < 0 || size_t(count) > roots[i].VariableCount) { Clear(); return false; }
            p = At(p)->End();
        }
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
            if (row.Value) Find(row.Key->Id)->Destroy(row.Value);
        }
        _ready = false;
        _rows.reset();
        _runs.reset();
        _ranges.reset();
        _count = _capacity = _rangeCount = 0;
        _cursor.store(0, std::memory_order_relaxed);
        _begin = _end = nullptr;
        _entries = nullptr;
    }

    void Interpreter::Execute(const Instruction *pc, Variable **args) const
    {
        if (!pc || !_ready) return;
        const size_t index = FindIndex(pc->Id);
        if (index != SIZE_MAX) _runs[index](*pc, Visit(pc), args);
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
            const auto *entry = Find(pc->Id);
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
            bytes != key->Size - sizeof(Instruction)) return false;
        const int count = entry->Validate({data, bytes});
        if (count < 0 || count != entry->Validate({key->Data(), bytes})) return false;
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
            _rows.swap(rows);
            ++_capacity;
        }
        void *value = entry->Create(data);
        if (!value) return false;
        for (size_t j = _count; j > i; --j) _rows[j] = _rows[j-1];
        _rows[i] = {key, value};
        ++_count;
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
            _cursor.store(0, std::memory_order_relaxed);
        }
        return true;
    }
}
