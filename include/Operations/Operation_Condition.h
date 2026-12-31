#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    template<const Interpreter *Owner>
    struct Operation_ConditionConfig
    {
        Instruction ChildHeader;

        Operation<Owner> Child() const { return {&ChildHeader}; }

        bool Validate(size_t size) const
        {
            return ChildHeader.Size() == size && Child().Validate();
        }
    };

    template<const Interpreter *Owner>
    struct Operation_Condition
    {
        const Operation_ConditionConfig<Owner> &_config;

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            const auto child = _config.Child().OperationSignature();
            if (!child.Valid()) return child;
            return {child.NumberOfReturnVariables, child.NumberOfParameters + 1u, child.FirstReturn + 1u};
        }

        bool Initialize() const { return _config.Child().Initialize(); }

        void Execute(Variable **args) const
        {
            if (static_cast<bool>(*args[0]))
                _config.Child().Execute(args + 1);
        }
    };
}
