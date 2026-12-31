#pragma once

#include <cstddef>
#include <cstdint>

namespace OperationArchitecture
{
    // Align the address in the tune, since the prefix may only be word aligned.
    template<class Prefix>
    size_t DataOffset(const Prefix *prefix, size_t byteOffset, size_t alignment)
    {
        const size_t offset = sizeof(Prefix) + byteOffset;
        const auto address = reinterpret_cast<uintptr_t>(prefix) + offset;
        return offset + (-address & (alignment - 1));
    }

    template<class T = uint8_t, class Prefix>
    const T *Data(const Prefix *prefix, size_t byteOffset = 0)
    {
        return reinterpret_cast<const T *>(reinterpret_cast<const uint8_t *>(prefix) + DataOffset(prefix, byteOffset, alignof(T)));
    }
}
