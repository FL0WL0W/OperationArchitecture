#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    struct Operation_ConditionConfig
    {
        const Instruction &Header;

        template<const Interpreter *Owner>
        Operation<Owner> Child() const { return {Header.Child()}; }
    };

    template<const Interpreter *Owner>
    struct Operation_Condition : ConfiguredOperation<Operation_ConditionConfig>
    {
        static constexpr ChildLayout Children = ChildLayout::Single;

        OperationSignature Signature(OperationSignature child) const
        {
            return {child.NumberOfReturnVariables, child.NumberOfParameters + 1u, child.FirstReturn + 1u};
        }

        void Execute(Variable **args) const
        {
            if (static_cast<bool>(*args[0]))
                Configuration().template Child<Owner>().Execute(args + 1);
        }
    };
}
