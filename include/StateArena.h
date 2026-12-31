#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <utility>

namespace OperationArchitecture
{
    // Board storage is a fixed bump allocator. Without it, each allocation
    // owns a stable block until Reset. The caller destroys live objects first.
    class StateArena
    {
        struct alignas(std::max_align_t) Block { Block *Previous; };
        struct Release
        {
            void operator()(Block *block) const
            {
                while (block)
                {
                    auto *previous = block->Previous;
                    ::operator delete(block);
                    block = previous;
                }
            }
        };

        uint8_t *_data = nullptr;
        size_t _capacity = 0;
        size_t _used = 0;
        std::unique_ptr<Block, Release> _blocks;

        // Keep allocation and overflow checks shared across all operation types.
        [[gnu::noinline]] void *Reserve(size_t count, size_t elementSize, size_t alignment)
        {
            if (!count || !Valid()) return nullptr;

            // Account for the same alignment in both modes so StateBytes()
            // gives the space required by an equivalent fixed arena.
            const size_t available = (_data ? _capacity : SIZE_MAX) - _used;
            const size_t padding = -(reinterpret_cast<uintptr_t>(_data) + _used) % alignment;
            if (padding > available || count > (available - padding) / elementSize)
            {
                _used = SIZE_MAX;
                return nullptr;
            }
            const size_t bytes = count * elementSize;
            const size_t offset = _used + padding;
            _used = offset + bytes;
            if (_data) return _data + offset;
            return AllocateBlock(bytes);
        }

        void *AllocateBlock(size_t bytes)
        {
            void *memory = bytes <= SIZE_MAX - sizeof(Block)
                ? ::operator new(sizeof(Block) + bytes, std::nothrow) : nullptr;
            if (!memory)
            {
                _used = SIZE_MAX;
                return nullptr;
            }
            auto *block = ::new (memory) Block{_blocks.release()};
            _blocks.reset(block);
            return block + 1;
        }

    public:
        StateArena() = default;
        StateArena(void *data, size_t capacity) : _data(static_cast<uint8_t *>(data)), _capacity(capacity) {}

        bool Valid() const { return _used != SIZE_MAX && (_data || !_capacity); }
        const void *Storage() const { return _data; }
        size_t Bytes() const { return _used; }
        size_t Capacity() const { return _data ? _capacity : _used; }

        void Reset()
        {
            _blocks.reset();
            _used = 0;
        }

        template<class T, class... Args>
        T *Create(Args&&... args)
        {
            static_assert(alignof(T) <= alignof(std::max_align_t));
            void *space = Reserve(1, sizeof(T), alignof(T));
            return space ? ::new (space) T(std::forward<Args>(args)...) : nullptr;
        }

        // The owner must destroy non-trivial array elements before reuse.
        template<class T>
        T *Array(size_t count)
        {
            static_assert(alignof(T) <= alignof(std::max_align_t));
            void *space = Reserve(count, sizeof(T), alignof(T));
            return space ? ::new (space) T[count]() : nullptr;
        }
    };
}
