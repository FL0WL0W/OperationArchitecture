#include "Operations/Interpreter.h"
#include <algorithm>
#include <new>

namespace OperationArchitecture
{
    namespace
    {
        // Bound recursive frames and the number of local Variable pointers.
        constexpr size_t MaxDepth = 16;
        constexpr size_t MaxSlots = 255;
        const Instruction *At(const uint8_t *p) { return reinterpret_cast<const Instruction *>(p); }
        bool Before(const Instruction *a, const Instruction *b)
        {
            return reinterpret_cast<uintptr_t>(a) < reinterpret_cast<uintptr_t>(b);
        }
    }

    const OperationEntry *Interpreter::Find(uint32_t id) const
    {
        const auto *end = _entries + _entryCount;
        auto *it = std::lower_bound(_entries, end, id,
            [](const OperationEntry &e, uint32_t value) { return e.Id < value; });
        return it != end && it->Id == id ? it : nullptr;
    }

    size_t Interpreter::LowerBound(const Instruction *key, size_t first) const
    {
        if (first == _count) return first;
        const auto *rows = _rows.get();
        return std::lower_bound(rows + first, rows + _count, key,
            [](const InstanceRow &e, const Instruction *pc) { return Before(e.Key, pc); }) - rows;
    }

    void *Interpreter::Visit(Cursor &next, const Instruction *key) const
    {
        if (next == _count || Before(key, _rows[next].Key)) return nullptr;
        if (key != _rows[next].Key)
        {
            // A condition or a separately invoked child skipped stored state.
            next = LowerBound(key, next + 1);
            if (next == _count || key != _rows[next].Key) return nullptr;
        }
        return _rows[next++].Value;
    }

    // Return the minimum number of arguments the caller must provide.
    int Interpreter::Inspect(const Instruction *pc, const uint8_t *limit, size_t depth, size_t &instances) const
    {
        const auto *start = reinterpret_cast<const uint8_t *>(pc);
        const size_t remaining = limit - start;
        if (depth >= MaxDepth || remaining < sizeof(Instruction) || pc->Size < sizeof(Instruction)
            || pc->Size > remaining || pc->Size % 4) return -1;

        const auto *end = pc->End();
        if (pc->Id == Group)
        {
            int required = 0;
            for (auto p = pc->Data(); p < end; p = At(p)->End())
            {
                const int slots = Inspect(At(p), end, depth + 1, instances);
                if (slots < 0) return -1;
                required = std::max(required, slots);
            }
            return required;
        }
        if (pc->Id == Package || pc->Id == Condition)
        {
            const auto *child = pc->Child();
            const int slots = Inspect(child, end, depth + 1, instances);
            if (slots < 0) return -1;
            if (pc->Id == Condition)
                return child->End() == end && size_t(slots) < MaxSlots ? slots + 1 : -1;

            const auto count = size_t(end - child->End()) / sizeof(uint32_t);
            if (count != size_t(slots) || count > MaxSlots) return -1;
            const auto *ids = reinterpret_cast<const uint32_t *>(child->End());
            int forwarded = 0;
            for (size_t i = 0; i < count; ++i)
            {
                if (!ids[i]) ++forwarded;
                else if (!_variables->Get(ids[i])) return -1;
            }
            return forwarded;
        }

        const auto *entry = Find(pc->Id);
        if (!entry) return -1;
        const size_t bytes = end - pc->Data();
        const size_t prefix = entry->PayloadSize == SIZE_MAX ? bytes : entry->PayloadSize;
        if (prefix > bytes || prefix % 4) return -1;
        int slots = entry->Check(pc->Data(), prefix);
        if (slots < 0 || size_t(slots) > MaxSlots) return -1;
        if (entry->ChildSlots != OperationEntry::None)
        {
            const auto *child = pc->Child(prefix);
            const int childSlots = Inspect(child, end, depth + 1, instances);
            if (childSlots < 0 || child->End() != end) return -1;
            if (entry->ChildSlots == OperationEntry::Forward) slots = childSlots;
            else if (childSlots > entry->ChildSlots) return -1;
        }
        else if (prefix != bytes) return -1;
        instances += entry->Persistent;
        return slots;
    }

    bool Interpreter::Construct(const Instruction *pc)
    {
        if (pc->Id == Group)
        {
            for (auto p = pc->Data(); p < pc->End(); p = At(p)->End())
                if (!Construct(At(p))) return false;
            return true;
        }
        if (pc->Id == Package || pc->Id == Condition) return Construct(pc->Child());

        const auto &entry = *Find(pc->Id);
        if (entry.Initialize) entry.Initialize(pc->Data());
        if (!entry.Persistent) return true;
        // Reserve in flash order, construct children first, destroy parents first.
        auto &row = _rows[_count++];
        row = {pc, nullptr};
        OperationReference child{this, nullptr};
        if (entry.ChildSlots != OperationEntry::None)
        {
            child.Address = pc->Child(entry.PayloadSize);
            if (!Construct(child.Address)) return false;
        }
        row.Value = entry.Create(pc->Data(), child);
        return row.Value != nullptr;
    }

    bool Interpreter::Load(const void *data, size_t bytes, const OperationEntry *entries, size_t count,
                           VariableMap &variables, Root *roots, size_t rootCount)
    {
        Clear();
        if (roots)
            for (size_t i = 0; i < rootCount; ++i) roots[i].Address = nullptr;
        if (!data || reinterpret_cast<uintptr_t>(data) % 4 || !entries || !count || !roots || !rootCount)
            return false;
        for (size_t i = 0; i < count; ++i)
        {
            const auto &e = entries[i];
            if (e.Id == Group || e.Id == Condition || e.Id == Package ||
                (i && entries[i-1].Id >= e.Id) || !e.Check || !e.Run ||
                ((e.Persistent || e.Rebind) && (!e.Create || !e.Destroy)) ||
                (e.ChildSlots != OperationEntry::None && (!e.Persistent || e.PayloadSize == SIZE_MAX)))
                return false;
        }
        _begin = static_cast<const uint8_t *>(data);
        _end = _begin + bytes;
        _entries = entries;
        _entryCount = count;
        _variables = &variables;
        auto p = _begin;
        size_t instances = 0;
        for (size_t i = 0; i < rootCount; ++i)
        {
            const int slots = Inspect(At(p), _end, 0, instances);
            if (slots < 0 || size_t(slots) > roots[i].Slots) { Clear(); return false; }
            p = At(p)->End();
        }
        if (p != _end) { Clear(); return false; }
        if (instances)
        {
            _rows.reset(new (std::nothrow) InstanceRow[instances]);
            if (!_rows) { Clear(); return false; }
            _capacity = instances;
        }
        for (p = _begin; p < _end; p = At(p)->End())
            if (!Construct(At(p))) { Clear(); return false; }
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
        _count = _capacity = _entryCount = 0;
        _begin = _end = nullptr;
        _variables = nullptr;
        _entries = nullptr;
    }

    void OperationReference::Invoke(Variable **args) const
    {
        if (!Owner || !Address || !Owner->_ready) return;
        Interpreter::Cursor next = 0;
        Owner->Run(Address, args, next);
    }

    void Interpreter::Run(const Instruction *pc, Variable **args, Cursor &next) const
    {
        switch (pc->Id)
        {
        case Group:
            for (auto p = pc->Data(); p < pc->End(); p = At(p)->End())
                Run(At(p), args, next);
            break;
        case Condition:
            if (static_cast<bool>(*args[0])) Run(pc->Child(), args + 1, next);
            break;
        case Package:
        {
            const auto *child = pc->Child();
            const auto *ids = reinterpret_cast<const uint32_t *>(child->End());
            const size_t count = (pc->End() - child->End()) / sizeof(uint32_t);
            // Allocate only the validated number of pointers for this call.
            auto **frame = static_cast<Variable **>(__builtin_alloca(count * sizeof(Variable *)));
            for (size_t i = 0; i < count; ++i)
                frame[i] = ids[i] ? _variables->Get(ids[i]) : *args++;
            Run(child, frame, next);
            break;
        }
        default:
            Find(pc->Id)->Run(pc->Data(), Visit(next, pc), args);
        }
    }

    // Cold path. Verify the key is an actual instruction boundary, including
    // inside packages and scheduled children, without retaining a second index.
    const OperationEntry *Interpreter::Calibration(const Instruction *key) const
    {
        if (!_ready || !key) return nullptr;
        auto p = _begin;
        while (p < _end)
        {
            const auto *pc = At(p);
            if (Before(key, pc)) return nullptr;
            if (!Before(key, At(pc->End()))) { p = pc->End(); continue; }
            if (pc->Id == Group || pc->Id == Package || pc->Id == Condition)
            {
                if (pc == key || (pc->Id == Package && !Before(key, At(pc->Child()->End()))))
                    return nullptr;
                p = pc->Data();
                continue;
            }
            const auto *entry = Find(pc->Id);
            if (pc == key) return entry->Rebind ? entry : nullptr;
            if (entry->ChildSlots == OperationEntry::None) return nullptr;
            p = pc->Data() + entry->PayloadSize;
        }
        return nullptr;
    }

    bool Interpreter::Override(const Instruction *key, const void *data, size_t bytes)
    {
        const auto *entry = Calibration(key);
        if (!entry || !data || reinterpret_cast<uintptr_t>(data) % 4 ||
            bytes != key->Size - sizeof(Instruction) ||
            entry->Check(data, bytes) != entry->Check(key->Data(), bytes)) return false;
        const size_t i = LowerBound(key);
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
        void *value = entry->Create(data, {this, nullptr});
        if (!value) return false;
        for (size_t j = _count; j > i; --j) _rows[j] = _rows[j-1];
        _rows[i] = {key, value};
        ++_count;
        return true;
    }

    bool Interpreter::Reset(const Instruction *key)
    {
        const auto *entry = Calibration(key);
        if (!entry) return false;
        const size_t i = LowerBound(key);
        if (i == _count || _rows[i].Key != key) return true;
        if (entry->Persistent) entry->Rebind(_rows[i].Value, key->Data());
        else
        {
            entry->Destroy(_rows[i].Value);
            for (size_t j = i + 1; j < _count; ++j) _rows[j-1] = _rows[j];
            --_count;
        }
        return true;
    }
}
