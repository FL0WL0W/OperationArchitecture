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

        size_t VariableCount(size_t childCount) const { return childCount; }

        void Execute(Variable **args) const
        {
            auto child = Configuration().template First<Owner>();
            const auto *end = Configuration().End();
            while (child.Address != end)
            {
                child.Execute(args);
                child.Address = child.Address->Next();
            }
        }
    };
}
