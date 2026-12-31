#pragma once

#include "Operations/Operation.h"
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
        template<class Op, class = void>
        struct Layout
        {
            using Config = void;
            static constexpr bool Persistent = !std::is_empty_v<Op>;
            static constexpr size_t PayloadSize = 0;
        };

        template<class Op>
        struct Layout<Op, std::void_t<decltype(Op::_config)>>
        {
            using Config = std::remove_const_t<std::remove_reference_t<decltype(Op::_config)>>;
            static_assert(std::is_same_v<decltype(Op::_config), const Config &>,
                "Expected a const Config &_config member");

            // A configuration reference alone needs no persistent storage.
            static constexpr bool Persistent = sizeof(Op) > sizeof(const Config *);
            static constexpr size_t PayloadSize = sizeof(Config);
        };

        template<class Op> using Config = typename Layout<Op>::Config;
        template<class Op> constexpr bool Configured = !std::is_void_v<Config<Op>>;
        template<class Op> constexpr bool Persistent = Layout<Op>::Persistent;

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

        template<class T, class = void> constexpr bool HasValidate = false;
        template<class T> constexpr bool HasValidate<T, std::void_t<decltype(std::declval<const T &>().Validate())>> = true;

        template<class T, class = void> constexpr bool HasSizedValidate = false;
        template<class T> constexpr bool HasSizedValidate<T,
            std::void_t<decltype(std::declval<const T &>().Validate(size_t{}))>> = true;

        template<class Op, class = void> constexpr bool HasCreate = false;
        template<class Op> constexpr bool HasCreate<Op, std::void_t<decltype(&Op::Create)>> = true;

        template<class Op, class = void> constexpr bool HasSignature = false;
        template<class Op> constexpr bool HasSignature<Op,
            std::void_t<decltype(std::declval<const Op &>().OperationSignature())>> = true;
    }

    template<class Op>
    class Instance final : public Op
    {
        Instance(const void *config, std::true_type)
            : Op{*static_cast<const Binding::Config<Op> *>(config)} { }
        Instance(const void *, std::false_type) : Op{} { }

    public:
        explicit Instance(const void *config)
            : Instance(config, std::bool_constant<Binding::Configured<Op>>{}) { }
    };

    namespace Binding
    {
        // Signatures are needed before construction and may only depend on the tune.
        template<class Op>
        OperationSignature Signature(const Instruction &header)
        {
            if constexpr (!HasSignature<Op>) return Method<Op>::Signature;
            else return Instance<Op>(header.Data()).OperationSignature();
        }

        template<class Op>
        bool ValidateConfig(const Instruction &header)
        {
            if (header.Size() < sizeof(Instruction)) return false;
            const size_t size = header.Size() - sizeof(Instruction);
            using C = Config<Op>;
            if constexpr (!Configured<Op>) return size == 0;
            else
            {
                static_assert(alignof(C) <= alignof(Instruction));
                if (size < sizeof(C)) return false;
                if constexpr (HasSizedValidate<C>) return header.Data<C>()->Validate(size);
                else
                {
                    if (size != ((sizeof(C) + 3) & ~size_t(3))) return false;
                    if constexpr (HasValidate<C>) return header.Data<C>()->Validate();
                    else return true;
                }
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

    // Factories run once, after all configurations have passed validation.
    // Request memory only through the arena. Hardware setup belongs in Initialize.
    template<class Op>
    constexpr OperationEntry BindResource(uint32_t id, size_t size,
        void *(*create)(StateArena &, const void *))
    {
        OperationEntry entry{id,
            Binding::ValidateConfig<Op>, Binding::Signature<Op>,
            [](const Instruction &, void *instance, Variable **args) __attribute__((always_inline)) {
                Binding::Method<Op>::Call(*static_cast<Op *>(instance), args);
            }, create, [](void *instance) { static_cast<Op *>(instance)->~Op(); }, true};
        entry.PayloadSize = size;
        if constexpr (Binding::HasValidate<Op>)
            entry.Validate = [](const Instruction &, void *instance) {
                return static_cast<Op *>(instance)->Validate();
            };
        if constexpr (Binding::HasInitialize<Op>)
            entry.Initialize = [](const Instruction &, void *instance) {
                return Binding::Initialize(*static_cast<Op *>(instance));
            };
        return entry;
    }

    template<class Op>
    constexpr OperationEntry Bind(uint32_t id)
    {
        OperationEntry entry{};
        if constexpr (Binding::HasCreate<Op>)
            entry = BindResource<Op>(id, Binding::Layout<Op>::PayloadSize, Op::Create);
        else if constexpr (Binding::Persistent<Op> && Binding::Configured<Op> && !std::is_aggregate_v<Op>)
        {
            entry = BindResource<Op>(id, sizeof(Binding::Config<Op>), [](StateArena &arena, const void *data) -> void * {
                return arena.Create<Op>(*static_cast<const Binding::Config<Op> *>(data));
            });
        }
        else
        {
            using Adapter = Instance<Op>;
            constexpr bool persistent = Binding::Persistent<Op>;
            entry.Id = id;
            entry.PayloadSize = Binding::Layout<Op>::PayloadSize;
            entry.ValidateConfig = Binding::ValidateConfig<Op>;
            entry.OperationSignature = Binding::Signature<Op>;
            entry.Run = [](const Instruction &instruction, void *instance, Variable **args) __attribute__((always_inline)) {
                if constexpr (persistent)
                    Binding::Method<Op>::Call(*static_cast<Adapter *>(instance), args);
                else
                {
                    Adapter temporary(instruction.Data());
                    Binding::Method<Op>::Call(temporary, args);
                }
            };
            if constexpr (persistent)
            {
                entry.Persistent = true;
                entry.Create = [](StateArena &arena, const void *data) -> void * {
                    return arena.Create<Adapter>(data);
                };
                entry.Destroy = [](void *instance) { static_cast<Adapter *>(instance)->~Adapter(); };
            }
            if constexpr (Binding::HasValidate<Op>)
            {
                entry.Validate = [](const Instruction &instruction, void *instance) {
                    if constexpr (persistent) return static_cast<Adapter *>(instance)->Validate();
                    else return Adapter(instruction.Data()).Validate();
                };
            }
            if constexpr (Binding::HasInitialize<Op>)
            {
                entry.Initialize = [](const Instruction &instruction, void *instance) {
                    if constexpr (persistent) return Binding::Initialize(*static_cast<Adapter *>(instance));
                    else
                    {
                        Adapter temporary(instruction.Data());
                        return Binding::Initialize(temporary);
                    }
                };
            }
        }
        return entry;
    }

    // Keep references to the named pointers so C++17 can bind board subobjects.
    // Discard the unavailable branch before instantiating the operation.
    template<template<auto *const &...> class Op, auto *const &... Services>
    constexpr auto Bind(uint32_t id)
    {
        if constexpr (((Services != nullptr) && ...))
            return Bind<Op<Services...>>(id);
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
