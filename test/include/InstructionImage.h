#pragma once

#include "Operations/OperationRegistry.h"
#include <cstring>
#include <initializer_list>
#include <vector>

// Test instructions use host byte order. The application adds its own header and CRC.
struct InstructionImage
{
    std::vector<uint32_t> words;

    template<class T> void append(const T &value)
    {
        const size_t i = words.size();
        words.resize(i + (sizeof(value) + 3) / 4);
        std::memcpy(&words[i], &value, sizeof(value));
    }

    size_t open(uint32_t id)
    {
        const auto i = words.size();
        words.insert(words.end(), {id, 0});
        return i;
    }

    void close(size_t i) { words[i + 1] = (words.size() - i) * sizeof(uint32_t); }

    size_t leaf(uint32_t id)
    {
        const auto i = open(id);
        close(i);
        return i;
    }

    template<class T> size_t leaf(uint32_t id, const T &data)
    {
        const auto i = open(id);
        append(data);
        close(i);
        return i;
    }

    template<class T> size_t constant(OperationArchitecture::VariableType type, T value)
    {
        const auto i = open(10005);
        append(type);
        append(value);
        close(i);
        return i;
    }

    template<class F> void package(std::initializer_list<uint32_t> ids, F child)
    {
        const auto i = open(10000);
        child();
        words.insert(words.end(), ids);
        close(i);
    }

    const OperationArchitecture::Instruction *at(size_t i) const
    {
        return reinterpret_cast<const OperationArchitecture::Instruction *>(&words[i]);
    }

    size_t bytes() const { return words.size() * sizeof(uint32_t); }
};
