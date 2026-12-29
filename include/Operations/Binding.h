#pragma once

#include "Operations/Interpreter.h"
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

namespace OperationArchitecture
{
    template<class C>
    class ConfiguredOperation
    {
    public:
        using Config = C;

    protected:
        ConfiguredOperation() = default;
        explicit ConfiguredOperation(const Config *config) : _configuration(config) { }

        const Config &Configuration() const { return *_configuration; }
        const Config *_configuration = nullptr;
    };

    namespace Binding
    {
        template<class Op, class = void> constexpr bool Configured = false;
        template<class Op> constexpr bool Configured<Op, std::void_t<typename Op::Config>> =
            std::is_base_of_v<ConfiguredOperation<typename Op::Config>, Op>;

        // A standard-layout class can have data members in only one class
        // in its hierarchy. The config pointer already occupies that base.
        template<class Op> constexpr bool Persistent = Configured<Op>
            ? !std::is_standard_layout_v<Op> : !std::is_empty_v<Op>;

        template<class R> struct Outputs
        {
            static constexpr size_t Count = 1;
            static void Store(Variable **args, R value) { *args[0] = std::move(value); }
        };
        template<> struct Outputs<void> { static constexpr size_t Count = 0; };
        template<class... R> struct Outputs<std::tuple<R...>>
        {
            static constexpr size_t Count = sizeof...(R);
            static void Store(Variable **args, std::tuple<R...> result)
            {
                size_t i = 0;
                std::apply([&](auto&&... values) { ((*args[i++] = std::move(values)), ...); }, result);
            }
        };

        template<class Fn> struct Signature;
        template<class R, class... Args> struct Signature<R (*)(Args...)>
        {
            static constexpr size_t Slots = Outputs<R>::Count + sizeof...(Args);
            template<class Op, size_t... I>
            static void Invoke(Op &op, Variable **args, std::index_sequence<I...>)
            {
                if constexpr (std::is_void_v<R>)
                    op.Execute(*args[I]...);
                else
                    Outputs<R>::Store(args, op.Execute(*args[Outputs<R>::Count + I]...));
            }
            template<class Op> static void Call(Op &op, Variable **args)
            {
                Invoke(op, args, std::index_sequence_for<Args...>{});
            }
        };
        template<class C, class R, class... A>
        struct Signature<R (C::*)(A...)> : Signature<R (*)(A...)> {};
        template<class C, class R, class... A>
        struct Signature<R (C::*)(A...) const> : Signature<R (*)(A...)> {};

        template<class Op, class = void> struct Method : Signature<decltype(&Op::Execute)> {};
        // Operations with a data-dependent arity can provide a frame handler
        // and a custom Check function in the registration table.
        template<class Op> struct Method<Op, std::void_t<decltype(&Op::ExecuteFrame)>>
        {
            static constexpr size_t Slots = Op::Slots;
            static void Call(Op &op, Variable **args) { op.ExecuteFrame(args); }
        };
        template<class C, class = void> constexpr bool HasValidation = false;
        template<class C> constexpr bool HasValidation<C,
            std::void_t<decltype(std::declval<const C &>().Valid(size_t{}))>> = true;

        template<class Op, class = void> constexpr bool HasInitialize = false;
        template<class Op> constexpr bool HasInitialize<Op, std::void_t<decltype(&Op::Initialize)>> = true;

        template<class Op, class = void> constexpr bool HasCheck = false;
        template<class Op> constexpr bool HasCheck<Op, std::void_t<decltype(&Op::Check)>> = true;

        template<class Op, class = void> constexpr bool HasCreate = false;
        template<class Op> constexpr bool HasCreate<Op, std::void_t<decltype(&Op::Create)>> = true;

        template<class Op, class = void> constexpr size_t PayloadSize = 0;
        template<class Op> constexpr size_t PayloadSize<Op, std::void_t<typename Op::Config>> = sizeof(typename Op::Config);

        template<class Op, class = void> constexpr int ChildSlots = OperationEntry::None;
        template<class Op> constexpr int ChildSlots<Op, std::void_t<decltype(Op::ChildSlots)>> = Op::ChildSlots;

        template<class Op> int Check(const void *data, size_t bytes)
        {
            if constexpr (Configured<Op>)
            {
                using C = typename Op::Config;
                static_assert(alignof(C) <= alignof(Instruction));
                if (bytes < sizeof(C)) return -1;
                if constexpr (HasValidation<C>)
                {
                    if (!static_cast<const C *>(data)->Valid(bytes)) return -1;
                }
                else if (bytes != ((sizeof(C) + 3) & ~size_t(3))) return -1;
            }
            else if (bytes) return -1;
            return int(Method<Op>::Slots);
        }
    }

    template<class Op>
    class Instance final : public Op
    {
    public:
        explicit Instance(const void *config)
        {
            if constexpr (Binding::Configured<Op>) Rebind(config);
        }

        void Rebind(const void *config)
        {
            this->_configuration = static_cast<const typename Op::Config *>(config);
        }
    };

    // Operations with explicit setup/teardown may contain
    // an embedded operation. Check runs for the whole tune before any setup.
    template<class Op>
    constexpr OperationEntry BindResource(uint32_t id, size_t bytes,
        void *(*create)(const void *, OperationReference), int childSlots = OperationEntry::None)
    {
        return { id, [](const void *, size_t) { return int(Binding::Method<Op>::Slots); },
            [](const void *, void *instance, Variable **args) {
                Binding::Method<Op>::Call(*static_cast<Op *>(instance), args);
            }, create, [](void *instance) { delete static_cast<Op *>(instance); },
            true, childSlots, bytes };
    }

    template<class Op>
    constexpr OperationEntry Bind(uint32_t id)
    {
        OperationEntry entry{};
        if constexpr (Binding::HasCreate<Op>)
            entry = BindResource<Op>(id, Binding::PayloadSize<Op>, Op::Create, Binding::ChildSlots<Op>);
        else
        {
            using Adapter = Instance<Op>;
            constexpr bool persistent = Binding::Persistent<Op>;
            entry = {id, Binding::Check<Op>,
                [](const void *data, void *instance, Variable **args) {
                    if constexpr (!persistent)
                    {
                        if (!instance)
                        {
                            Adapter temporary(data);
                            Binding::Method<Op>::Call(temporary, args);
                            return;
                        }
                    }
                    Binding::Method<Op>::Call(*static_cast<Adapter *>(instance), args);
                }};
            if constexpr (persistent || Binding::Configured<Op>)
            {
                entry.Persistent = persistent;
                entry.Create = [](const void *data, OperationReference) -> void * { return new (std::nothrow) Adapter(data); };
                entry.Destroy = [](void *instance) { delete static_cast<Adapter *>(instance); };
            }
            if constexpr (Binding::Configured<Op>)
                entry.Rebind = [](void *instance, const void *data) { static_cast<Adapter *>(instance)->Rebind(data); };
        }
        if constexpr (Binding::HasCheck<Op>)
            entry.Check = Op::Check;
        if constexpr (Binding::HasInitialize<Op>)
        {
            entry.Initialize = Op::Initialize;
            entry.Rebind = nullptr;
        }
        return entry;
    }

    // Keep references to the named pointers so C++17 can bind board subobjects.
    // Discard the unavailable branch before instantiating the operation.
    template<template<auto *const &...> class Operation, auto *const &... Services>
    constexpr auto Bind(uint32_t id)
    {
        if constexpr (((Services != nullptr) && ...))
        {
            auto entry = Bind<Operation<Services...>>(id);
            // Hardware bindings require setup on restart.
            entry.Rebind = nullptr;
            return entry;
        }
        else
            return nullptr;
    }

    // Missing dependencies yield nullptr_t, so the array has no empty slots.
    template<class... Entries>
    constexpr auto MakeOperations(Entries... entries)
    {
        constexpr size_t count = (size_t{0} + ... + !std::is_null_pointer_v<Entries>);
        std::array<OperationEntry, count> result{};
        size_t index = 0;
        auto append = [&](auto entry) {
            if constexpr (!std::is_null_pointer_v<decltype(entry)>)
                result[index++] = entry;
        };
        (append(entries), ...);
        return result;
    }
}
