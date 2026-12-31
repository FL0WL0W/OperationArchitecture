#pragma once

#include "Operations/Binding.h"
#include "VariableMap.h"

namespace OperationArchitecture
{
    // The fixed prefix is followed by Count variable IDs and one instruction.
    template<const Interpreter *Owner>
    struct Operation_PackageConfig
    {
        uint32_t Count;

        const uint32_t *Ids() const { return Data<uint32_t>(this); }

        const Instruction *ChildAddress() const
        {
            return Data<Instruction>(this, Count * sizeof(uint32_t));
        }

        Operation<Owner> Child() const { return {ChildAddress()}; }

        bool Validate(size_t size) const
        {
            constexpr size_t minimum = sizeof(*this) + sizeof(Instruction);
            if (Count > 255 || size < minimum ||
                Count > (size - minimum) / sizeof(uint32_t)) return false;
            const auto child = Child();
            return child.Validate() && sizeof(*this) + Count * sizeof(uint32_t) + child.Address->Size() == size;
        }
    };

    template<VariableMap *Variables, const Interpreter *Owner>
    struct Operation_Package
    {
        const Operation_PackageConfig<Owner> &_config;

        bool Validate() const
        {
            const size_t count = _config.Count;
            const auto *ids = _config.Ids();
            for (size_t i = 0; i < count; ++i)
                if (ids[i] && !Variables->Get(ids[i])) return false;
            return true;
        }

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            const auto child = _config.Child().OperationSignature();
            if (!child.Valid() || _config.Count != child.VariableCount())
                return OperationArchitecture::OperationSignature::Invalid();

            const auto *ids = _config.Ids();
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

        bool Initialize() const { return _config.Child().Initialize(); }

        [[gnu::always_inline]] void Execute(Variable **args) const
        {
            const size_t count = _config.Count;
            const auto *ids = _config.Ids();
            // Allocate only the validated number of pointers for this call.
            auto **frame = static_cast<Variable **>(__builtin_alloca(count * sizeof(Variable *)));
            // Validate checks the mapped IDs. A zero ID requires a caller argument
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
            _config.Child().Execute(frame);
        }
    };
}
