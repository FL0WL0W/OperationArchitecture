#pragma once

#include "Operations/OperationSignature.h"
#include "Variable.h"

namespace OperationArchitecture
{
    struct Operation_Copy
    {
        static constexpr OperationSignature Signature{1, 1};

        void Execute(Variable **variables) const
        {
            *variables[0] = *variables[1];
        }
    };
}
