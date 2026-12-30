#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_GroupConfig
    {
        const Instruction &Header;

        template<const Interpreter *Owner>
        Operation<Owner> First() const { return {Header.Child()}; }

        const Instruction *End() const { return Header.Next(); }
    };

    template<const Interpreter *Owner>
    struct Operation_Group : ConfiguredOperation<Operation_GroupConfig>
    {
        static constexpr ChildLayout Children = ChildLayout::Sequence;

        OperationSignature Signature(OperationSignature child) const { return child; }

        void Execute(Variable **args) const
        {
            auto child = Configuration().template First<Owner>();
            const auto *end = Configuration().End();
            while (child.Address != end)
            {
                const auto *next = child.Address->Next();
                child.Execute(args);
                child.Address = next;
            }
        }
    };
}
