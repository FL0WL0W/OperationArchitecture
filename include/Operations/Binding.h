#pragma once

#include "Operations/Operation.h"
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

// Keep Execute in the dispatch thunk without forcing inlining at unrelated call sites.
#if defined(__clang__) && __has_cpp_attribute(clang::always_inline)
#define OPERATION_INLINE_CALL [[clang::always_inline]]
#else
#define OPERATION_INLINE_CALL
#endif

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

        template<class Op, class = void> constexpr bool HasInitialize = false;
        template<class Op> constexpr bool HasInitialize<Op, std::void_t<decltype(&Op::Initialize)>> = true;

        // Setup-only operations take no arguments and do nothing during a walk.
        template<class Op, class Fn = void> struct Method
        {
            static_assert(HasInitialize<Op> && std::is_void_v<Fn>, "Expected Execute or Initialize");
            static constexpr OperationSignature Signature{};
            [[gnu::always_inline]] static void Call(Op &, Variable **) {}
        };
        template<class Op>
        struct Method<Op, std::void_t<decltype(&Op::Execute)>> : Method<Op, decltype(&Op::Execute)> {};

        template<class Op, class C, class R, class... Args>
        struct Method<Op, R (C::*)(Args...)> : Method<Op, R (*)(Args...)> {};
        template<class Op, class C, class R, class... Args>
        struct Method<Op, R (C::*)(Args...) const> : Method<Op, R (*)(Args...)> {};

        // Raw operations declare a signature or compute it from their config.
        template<class Op> struct Method<Op, void (*)(Variable **)>
        {
            static constexpr OperationSignature Signature = Op::Signature;
            [[gnu::always_inline]] static void Call(Op &op, Variable **args)
            {
                OPERATION_INLINE_CALL op.Execute(args);
            }
        };

        template<class Op, class R, class... Args> struct Method<Op, R (*)(Args...)>
        {
            static constexpr OperationSignature Signature{Outputs<R>::Count, sizeof...(Args)};
            template<size_t... I>
            [[gnu::always_inline]] static void Invoke(Op &op, Variable **args, std::index_sequence<I...>)
            {
                if constexpr (std::is_void_v<R>)
                    OPERATION_INLINE_CALL op.Execute(*args[I]...);
                else OPERATION_INLINE_CALL
                {
                    // Give packed return values a word-aligned buffer without weakening stricter alignment.
                    alignas(R) alignas(4) R result = op.Execute(*args[Outputs<R>::Count + I]...);
                    Outputs<R>::Store(args, std::move(result));
                }
            }
            [[gnu::always_inline]] static void Call(Op &op, Variable **args)
            {
                Invoke(op, args, std::index_sequence_for<Args...>{});
            }
        };

        template<class Op, class = void> constexpr bool Inline = false;
        template<class Op> constexpr bool Inline<Op, std::void_t<decltype(Op::Children)>> = true;

        template<class Op, class = void> constexpr bool HasContextValid = false;
        template<class Op> constexpr bool HasContextValid<Op,
            std::void_t<decltype(std::declval<Op &>().Valid(std::declval<const Validation &>()))>> = true;

        template<class Op, class = void> constexpr bool DynamicSignature = false;
        template<class Op> constexpr bool DynamicSignature<Op,
            std::void_t<decltype(std::declval<const Op &>().Signature())>> = true;

        template<class Op, class = void> constexpr bool HasCreate = false;
        template<class Op> constexpr bool HasCreate<Op, std::void_t<decltype(&Op::Create)>> = true;

        template<class Op, class = void> constexpr bool HasConfigConstructor = false;
        template<class Op> constexpr bool HasConfigConstructor<Op, std::void_t<typename Op::Config>> =
            std::is_constructible_v<Op, const typename Op::Config *>;

        template<class Op, class = void> constexpr size_t PayloadSize = 0;
        template<class Op> constexpr size_t PayloadSize<Op, std::void_t<typename Op::Config>> = sizeof(typename Op::Config);

        template<class Op, class = void> constexpr bool HasChild = false;
        template<class Op> constexpr bool HasChild<Op, std::void_t<decltype(Op::ChildSignature)>> = true;

        template<class Op, class = void> constexpr bool ForwardsChild = false;
        template<class Op> constexpr bool ForwardsChild<Op, std::void_t<decltype(Op::ChildSignature)>> =
            std::is_same_v<decltype(Op::ChildSignature), const OperationEntry::Forward>;

        template<class Op>
        bool Valid(Op &op, const Validation &validation)
        {
            if constexpr (HasContextValid<Op>) return op.Valid(validation);
            else if constexpr (HasSizedValid<Op>) return op.Valid(validation.Bytes);
            else if constexpr (HasValid<Op>) return op.Valid();
            else return true;
        }

        template<class Op>
        OperationSignature Validate(Op &op, const Validation &validation)
        {
            if constexpr (Configured<Op>)
            {
                using C = typename Op::Config;
                static_assert(alignof(C) <= alignof(Instruction));
                if (!validation.Data || validation.Bytes < sizeof(C)) return OperationSignature::Invalid();
                if constexpr (HasSizedValid<const C>)
                    static_assert(HasSizedValid<Op> || HasContextValid<Op>, "Pass the payload size to the config validator");
                else if (validation.Bytes != ((sizeof(C) + 3) & ~size_t(3))) return OperationSignature::Invalid();
            }
            else if (validation.Bytes) return OperationSignature::Invalid();

            if (!Valid(op, validation)) return OperationSignature::Invalid();
            if constexpr (ForwardsChild<Op>)
                return validation.ChildSignature;
            else
            {
                if constexpr (HasChild<Op>)
                {
                    if (validation.ChildSignature != Op::ChildSignature) return OperationSignature::Invalid();
                }
                if constexpr (DynamicSignature<Op>) return op.Signature();
                else return Method<Op>::Signature;
            }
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

    // Factories run first to measure storage, then to construct in place.
    // Request memory only through the arena. Hardware setup belongs in Initialize.
    template<class Op>
    constexpr OperationEntry BindResource(uint32_t id, size_t bytes,
        void *(*create)(StateArena &, const void *))
    {
        OperationEntry entry{id,
            [](const Validation &validation) {
                if (!validation.Instance) return OperationSignature::Invalid();
                return Binding::Validate(*static_cast<Op *>(validation.Instance), validation);
            },
            [](const Instruction &, void *instance, Variable **args) __attribute__((always_inline)) {
                Binding::Method<Op>::Call(*static_cast<Op *>(instance), args);
            }, create, [](void *instance) { static_cast<Op *>(instance)->~Op(); }, true};
        entry.PayloadSize = bytes;
        if constexpr (Binding::HasChild<Op>)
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
                if (!validation.Header) return OperationSignature::Invalid();
                const typename Op::Config config{*validation.Header};
                Instance<Op> operation(&config);
                if (!Binding::Valid(operation, validation)) return OperationSignature::Invalid();
                return operation.Signature(validation.ChildSignature);
            };
            entry.Run = [](const Instruction &instruction, void *, Variable **args) __attribute__((always_inline)) {
                const typename Op::Config config{instruction};
                OPERATION_INLINE_CALL Instance<Op>(&config).Execute(args);
            };
        }
        else if constexpr (Binding::HasCreate<Op>)
            entry = BindResource<Op>(id, Binding::PayloadSize<Op>, Op::Create);
        else if constexpr (Binding::HasConfigConstructor<Op> && Binding::Persistent<Op>)
        {
            entry = BindResource<Op>(id, sizeof(typename Op::Config), [](StateArena &arena, const void *data) -> void * {
                return arena.Create<Op>(static_cast<const typename Op::Config *>(data));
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
            entry.Run = [](const Instruction &instruction, void *instance, Variable **args) __attribute__((always_inline)) {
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
                entry.Create = [](StateArena &arena, const void *data) -> void * {
                    if constexpr (persistent) return arena.Create<Adapter>(data);
                    else return new (std::nothrow) Adapter(data); // Live override only.
                };
                entry.Destroy = [](void *instance) {
                    if constexpr (persistent) static_cast<Adapter *>(instance)->~Adapter();
                    else delete static_cast<Adapter *>(instance);
                };
            }
            if constexpr (Binding::HasChild<Op>)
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
            else if constexpr (Binding::Configured<Op> && !Binding::HasChild<Op>)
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

#undef OPERATION_INLINE_CALL
