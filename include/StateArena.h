#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>

namespace OperationArchitecture
{
    // With no backing storage the same allocations measure the layout without
    // constructing objects. The interpreter destroys live objects before reuse.
    class StateArena
    {
        uint8_t *_data;
        size_t _capacity;
        size_t _used = 0;

        template<class T>
        void *Reserve(size_t count)
        {
            static_assert(alignof(T) <= alignof(std::max_align_t));
            if (!count || !Valid()) return nullptr;
            const size_t padding = -(reinterpret_cast<uintptr_t>(_data) + _used) % alignof(T);
            if (padding > _capacity - _used || count > (_capacity - _used - padding) / sizeof(T))
            {
                _used = SIZE_MAX;
                return nullptr;
            }
            const size_t offset = _used + padding;
            _used = offset + count * sizeof(T);
            return _data ? _data + offset : nullptr;
        }

    public:
        StateArena() : _data(nullptr), _capacity(SIZE_MAX) {}
        StateArena(void *data, size_t capacity) : _data(static_cast<uint8_t *>(data)), _capacity(capacity) {}

        bool Valid() const { return _used != SIZE_MAX; }
        size_t Bytes() const { return _used; }

        template<class T, class... Args>
        T *Create(Args&&... args)
        {
            void *space = Reserve<T>(1);
            return space ? ::new (space) T(std::forward<Args>(args)...) : nullptr;
        }

        // The owner must destroy non-trivial array elements before reuse.
        template<class T>
        T *Array(size_t count)
        {
            void *space = Reserve<T>(count);
            return space ? ::new (space) T[count]() : nullptr;
        }
    };
}
