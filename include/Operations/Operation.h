#pragma once

#include "Operations/Interpreter.h"
#include <array>
#include <tuple>
#include <type_traits>
#include <utility>

namespace OperationArchitecture
{
    namespace Binding
    {
        template<class R> struct Outputs
        {
            static constexpr size_t Count = 1;
            static R Load(Variable *values) { return static_cast<R>(std::move(values[0])); }
            static void Store(Variable **args, R &&value) { *args[0] = std::move(value); }
        };
        template<> struct Outputs<void> { static constexpr size_t Count = 0; };
        template<class... R> struct Outputs<std::tuple<R...>>
        {
            static constexpr size_t Count = sizeof...(R);
            static std::tuple<R...> Load(Variable *values)
            {
                size_t i = 0;
                return {static_cast<R>(std::move(values[i++]))...};
            }
            static void Store(Variable **args, std::tuple<R...> &&result)
            {
                size_t i = 0;
                std::apply([&](auto&&... values) { ((*args[i++] = std::move(values)), ...); }, result);
            }
        };
    }

    template<const Interpreter *Owner>
    struct Operation
    {
        const Instruction *Address = nullptr;

        [[nodiscard]] bool Validate() const { return Owner->Validate(Address); }
        [[nodiscard]] bool Validate(OperationArchitecture::OperationSignature expected) const
        {
            return Owner->Validate(Address, expected);
        }
        [[nodiscard]] OperationArchitecture::OperationSignature OperationSignature() const
        {
            return Owner->OperationSignature(Address);
        }
        [[nodiscard]] bool Initialize() const { return Owner->Initialize(Address); }

        void Execute(Variable **args = nullptr) const
        {
            Owner->Execute(Address, args);
        }

        // Explicit types describe the outputs. Input types are deduced.
        template<class First = void, class... Rest, class... Inputs>
        auto Execute(Inputs... inputs) const
        {
            using Result = std::conditional_t<sizeof...(Rest) == 0, First, std::tuple<First, Rest...>>;
            using Outputs = Binding::Outputs<Result>;
            std::array<Variable, Outputs::Count> results{};
            std::array<Variable, sizeof...(Inputs)> parameters{Variable(std::move(inputs))...};
            std::array<Variable *, Outputs::Count + sizeof...(Inputs)> frame;
            size_t i = 0;
            for (auto &result : results) frame[i++] = &result;
            for (auto &input : parameters) frame[i++] = &input;
            Execute(frame.data());
            if constexpr (!std::is_void_v<Result>)
                return Outputs::Load(results.data());
        }
    };
}
