#pragma once

#include "Operations/Binding.h"
#include "VariableMap.h"

namespace OperationArchitecture
{
    struct Operation_PackageConfig
    {
        const Instruction &Header;

        template<const Interpreter *Owner>
        Operation<Owner> Child() const { return {Header.Child()}; }

        const uint32_t *Ids() const
        {
            return reinterpret_cast<const uint32_t *>(Header.Child()->End());
        }

        size_t Count() const
        {
            return (Header.End() - Header.Child()->End()) / sizeof(uint32_t);
        }
    };

    template<VariableMap *Variables, const Interpreter *Owner>
    struct Operation_Package : ConfiguredOperation<Operation_PackageConfig>
    {
        static constexpr ChildLayout Children = ChildLayout::SingleWithTrailingData;

        bool Valid(const Validation &validation) const
        {
            const size_t childCount = validation.ChildSignature.VariableCount();
            if (Configuration().Count() != childCount) return false;
            const auto *ids = Configuration().Ids();
            for (size_t i = 0; i < childCount; ++i)
                if (ids[i] && !Variables->Get(ids[i])) return false;
            return true;
        }

        OperationSignature Signature(OperationSignature child) const
        {
            const auto *ids = Configuration().Ids();
            size_t returns = 0;
            size_t parameters = 0;
            size_t firstReturn = 0;
            for (size_t i = 0; i < child.VariableCount(); ++i)
            {
                if (ids[i]) continue;
                if (child.IsReturn(i))
                {
                    if (!returns) firstReturn = parameters;
                    ++returns;
                }
                else ++parameters;
            }
            return {returns, parameters, firstReturn};
        }

        [[gnu::always_inline]] void Execute(Variable **args) const
        {
            const size_t count = Configuration().Count();
            const auto *ids = Configuration().Ids();
            // Allocate only the validated number of pointers for this call.
            auto **frame = static_cast<Variable **>(__builtin_alloca(count * sizeof(Variable *)));
            // Valid checks the mapped IDs. A zero ID requires a caller argument
            // in the validated signature, so an argument-free call has none.
            if (!args)
            {
                // Short argument lists cost more to set up than to walk one ID at a time.
#if defined(__clang__)
#pragma clang loop unroll(disable)
#endif
                for (size_t i = 0; i < count; ++i)
                    frame[i] = Variables->GetUnchecked(ids[i]);
            }
            else
            {
                for (size_t i = 0; i < count; ++i)
                    frame[i] = ids[i] ? Variables->GetUnchecked(ids[i]) : *args++;
            }
            Configuration().template Child<Owner>().Execute(frame);
        }
    };
}
