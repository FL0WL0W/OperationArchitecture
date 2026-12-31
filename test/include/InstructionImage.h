#pragma once

#include "Operations/OperationRegistry.h"
#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <vector>

// Test instructions use host byte order. The application adds its own header and CRC.
struct InstructionImage
{
    std::vector<uint32_t> words;
    std::vector<uint32_t> operationIds;

    OperationArchitecture::OperationTable operations() const
    {
        return {operationIds.data(), operationIds.size()};
    }

    template<class T> void append(const T &value)
    {
        const size_t i = words.size();
        words.resize(i + (sizeof(value) + 3) / 4);
        std::memcpy(&words[i], &value, sizeof(value));
    }

    size_t open(uint32_t id)
    {
        const auto i = words.size();
        const auto it = std::find(operationIds.begin(), operationIds.end(), id);
        const auto index = static_cast<uint16_t>(it - operationIds.begin());
        if (it == operationIds.end()) operationIds.push_back(id);
        words.push_back(OperationArchitecture::Instruction{index, 0}.Word);
        return i;
    }

    size_t openGroup(uint32_t count)
    {
        const auto i = open(10001);
        append(count);
        return i;
    }

    void close(size_t i)
    {
        const auto size = static_cast<uint32_t>((words.size() - i) * sizeof(uint32_t));
        words[i] = OperationArchitecture::Instruction{at(i)->Index(), size}.Word;
    }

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
        words.push_back(static_cast<uint32_t>(ids.size()));
        words.insert(words.end(), ids);
        child();
        close(i);
    }

    const OperationArchitecture::Instruction *at(size_t i) const
    {
        return reinterpret_cast<const OperationArchitecture::Instruction *>(&words[i]);
    }

    size_t bytes() const { return words.size() * sizeof(uint32_t); }
};
