#pragma once

#include "Operations/Operation.h"
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

namespace OperationArchitecture
{
    namespace Binding
    {
        template<class T, class = void> constexpr bool HasValid = false;
        template<class T> constexpr bool HasValid<T, std::void_t<decltype(std::declval<T &>().Valid())>> = true;

        template<class T, class = void> constexpr bool HasSizedValid = false;
        template<class T> constexpr bool HasSizedValid<T,
            std::void_t<decltype(std::declval<T &>().Valid(size_t{}))>> = true;
    }

    template<class C>
    class ConfiguredOperation
    {
    public:
        using Config = C;

        bool Valid(size_t bytes = (sizeof(Config) + 3) & ~size_t(3)) const
        {
            if constexpr (Binding::HasSizedValid<const Config>) return Configuration().Valid(bytes);
            else if constexpr (Binding::HasValid<const Config>) return Configuration().Valid();
            else return true;
        }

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

        template<class Op, class Fn = decltype(&Op::Execute)> struct Method;
        template<class Op, class C, class R, class... Args>
        struct Method<Op, R (C::*)(Args...)> : Method<Op, R (*)(Args...)> {};
        template<class Op, class C, class R, class... Args>
        struct Method<Op, R (C::*)(Args...) const> : Method<Op, R (*)(Args...)> {};

        // Raw operations declare VariableCount or compute it from their config.
        template<class Op> struct Method<Op, void (*)(Variable **)>
        {
            static constexpr size_t VariableCount = Op::VariableCount;
            static void Call(Op &op, Variable **args) { op.Execute(args); }
        };

        template<class Op, class R, class... Args> struct Method<Op, R (*)(Args...)>
        {
            static constexpr size_t VariableCount = Outputs<R>::Count + sizeof...(Args);
            template<size_t... I>
            static void Invoke(Op &op, Variable **args, std::index_sequence<I...>)
            {
                if constexpr (std::is_void_v<R>)
                    op.Execute(*args[I]...);
                else
                    Outputs<R>::Store(args, op.Execute(*args[Outputs<R>::Count + I]...));
            }
            static void Call(Op &op, Variable **args)
            {
                Invoke(op, args, std::index_sequence_for<Args...>{});
            }
        };

        template<class Op, class = void> constexpr bool HasInitialize = false;
        template<class Op> constexpr bool HasInitialize<Op, std::void_t<decltype(&Op::Initialize)>> = true;

        template<class Op, class = void> constexpr bool Inline = false;
        template<class Op> constexpr bool Inline<Op, std::void_t<decltype(Op::Children)>> = true;

        template<class Op, class = void> constexpr bool HasContextValid = false;
        template<class Op> constexpr bool HasContextValid<Op,
            std::void_t<decltype(std::declval<Op &>().Valid(std::declval<const Validation &>()))>> = true;

        template<class Op, class = void> constexpr bool DynamicCount = false;
        template<class Op> constexpr bool DynamicCount<Op,
            std::void_t<decltype(std::declval<const Op &>().VariableCount())>> = true;

        template<class Op, class = void> constexpr bool HasCreate = false;
        template<class Op> constexpr bool HasCreate<Op, std::void_t<decltype(&Op::Create)>> = true;

        template<class Op, class = void> constexpr bool HasConfigConstructor = false;
        template<class Op> constexpr bool HasConfigConstructor<Op, std::void_t<typename Op::Config>> =
            std::is_constructible_v<Op, const typename Op::Config *>;

        template<class Op, class = void> constexpr size_t PayloadSize = 0;
        template<class Op> constexpr size_t PayloadSize<Op, std::void_t<typename Op::Config>> = sizeof(typename Op::Config);

        template<class Op, class = void> constexpr int ChildVariableCount = OperationEntry::None;
        template<class Op> constexpr int ChildVariableCount<Op, std::void_t<decltype(Op::ChildVariableCount)>> = Op::ChildVariableCount;

        template<class Op>
        bool Valid(Op &op, const Validation &validation)
        {
            if constexpr (HasContextValid<Op>) return op.Valid(validation);
            else if constexpr (HasSizedValid<Op>) return op.Valid(validation.Bytes);
            else if constexpr (HasValid<Op>) return op.Valid();
            else return true;
        }

        template<class Op>
        int Validate(Op &op, const Validation &validation)
        {
            if constexpr (Configured<Op>)
            {
                using C = typename Op::Config;
                static_assert(alignof(C) <= alignof(Instruction));
                if (!validation.Data || validation.Bytes < sizeof(C)) return -1;
                if constexpr (HasSizedValid<const C>)
                    static_assert(HasSizedValid<Op> || HasContextValid<Op>, "Pass the payload size to the config validator");
                else if (validation.Bytes != ((sizeof(C) + 3) & ~size_t(3))) return -1;
            }
            else if (validation.Bytes) return -1;

            if (!Valid(op, validation)) return -1;
            if constexpr (ChildVariableCount<Op> >= 0)
            {
                if (validation.ChildVariableCount > size_t(Op::ChildVariableCount)) return -1;
            }
            if constexpr (ChildVariableCount<Op> == OperationEntry::Forward)
                return int(validation.ChildVariableCount);
            else if constexpr (DynamicCount<Op>)
                return int(op.VariableCount());
            else
                return int(Method<Op>::VariableCount);
        }

        template<class Op> bool Initialize(Op &op)
        {
            if constexpr (std::is_void_v<decltype(op.Initialize())>)
            {
                op.Initialize();
                return true;
            }
            else return op.Initialize();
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

    // Resource constructors bind configuration only. Initialize runs on the
    // same instance once every root has passed validation.
    template<class Op>
    constexpr OperationEntry BindResource(uint32_t id, size_t bytes,
        void *(*create)(const void *))
    {
        OperationEntry entry{id,
            [](const Validation &validation) {
                if (!validation.Instance) return -1;
                return Binding::Validate(*static_cast<Op *>(validation.Instance), validation);
            },
            [](const Instruction &, void *instance, Variable **args) {
                Binding::Method<Op>::Call(*static_cast<Op *>(instance), args);
            }, create, [](void *instance) { delete static_cast<Op *>(instance); }, true};
        entry.PayloadSize = bytes;
        if constexpr (Binding::ChildVariableCount<Op> != OperationEntry::None)
            entry.Children = ChildLayout::Single;
        if constexpr (Binding::HasInitialize<Op>)
            entry.Initialize = [](const void *, void *instance) {
                return Binding::Initialize(*static_cast<Op *>(instance));
            };
        return entry;
    }

    template<class Op>
    constexpr OperationEntry Bind(uint32_t id)
    {
        OperationEntry entry{};
        if constexpr (Binding::Inline<Op>)
        {
            static_assert(!Binding::Persistent<Op>);
            entry.Id = id;
            entry.PayloadSize = 0;
            entry.Children = Op::Children;
            entry.Validate = [](const Validation &validation) {
                if (!validation.Header) return -1;
                const typename Op::Config config{*validation.Header};
                Instance<Op> operation(&config);
                if (!Binding::Valid(operation, validation)) return -1;
                return int(operation.VariableCount(validation.ChildVariableCount));
            };
            entry.Run = [](const Instruction &instruction, void *, Variable **args) {
                const typename Op::Config config{instruction};
                Instance<Op>(&config).Execute(args);
            };
        }
        else if constexpr (Binding::HasCreate<Op>)
            entry = BindResource<Op>(id, Binding::PayloadSize<Op>, Op::Create);
        else if constexpr (Binding::HasConfigConstructor<Op> && Binding::Persistent<Op>)
        {
            entry = BindResource<Op>(id, sizeof(typename Op::Config), [](const void *data) -> void * {
                return new (std::nothrow) Op(static_cast<const typename Op::Config *>(data));
            });
        }
        else
        {
            using Adapter = Instance<Op>;
            constexpr bool persistent = Binding::Persistent<Op>;
            entry.Id = id;
            entry.Validate = [](const Validation &validation) {
                if constexpr (persistent)
                {
                    if (validation.Instance)
                        return Binding::Validate<Op>(*static_cast<Adapter *>(validation.Instance), validation);
                }
                Adapter temporary(validation.Data);
                return Binding::Validate<Op>(temporary, validation);
            };
            entry.Run = [](const Instruction &instruction, void *instance, Variable **args) {
                if constexpr (!persistent)
                {
                    if (!instance)
                    {
                        Adapter temporary(instruction.Data());
                        Binding::Method<Op>::Call(temporary, args);
                        return;
                    }
                }
                Binding::Method<Op>::Call(*static_cast<Adapter *>(instance), args);
            };
            if constexpr (persistent || Binding::Configured<Op>)
            {
                entry.Persistent = persistent;
                entry.Create = [](const void *data) -> void * { return new (std::nothrow) Adapter(data); };
                entry.Destroy = [](void *instance) { delete static_cast<Adapter *>(instance); };
            }
            if constexpr (Binding::ChildVariableCount<Op> != OperationEntry::None)
            {
                entry.Children = ChildLayout::Single;
                entry.PayloadSize = Binding::PayloadSize<Op>;
            }
            if constexpr (Binding::HasInitialize<Op>)
            {
                entry.Initialize = [](const void *data, void *instance) {
                    if constexpr (persistent) return Binding::Initialize(*static_cast<Adapter *>(instance));
                    else
                    {
                        Adapter temporary(data);
                        return Binding::Initialize(temporary);
                    }
                };
            }
            else if constexpr (Binding::Configured<Op> && Binding::ChildVariableCount<Op> == OperationEntry::None)
                entry.Rebind = [](void *instance, const void *data) { static_cast<Adapter *>(instance)->Rebind(data); };
        }
        return entry;
    }

    // Keep references to the named pointers so C++17 can bind board subobjects.
    // Discard the unavailable branch before instantiating the operation.
    template<template<auto *const &...> class Op, auto *const &... Services>
    constexpr auto Bind(uint32_t id)
    {
        if constexpr (((Services != nullptr) && ...))
        {
            auto entry = Bind<Op<Services...>>(id);
            // Hardware bindings require setup on restart.
            entry.Rebind = nullptr;
            return entry;
        }
        else
            return nullptr;
    }

    // Missing dependencies yield nullptr_t, so the array has no empty entries.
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
