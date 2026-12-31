#pragma once

#include "Operations/Binding.h"

namespace OperationArchitecture
{
    template<const Interpreter *Owner>
    struct Operation_GroupConfig
    {
        uint32_t Count;

        Operation<Owner> First() const { return {Data<Instruction>(this)}; }

        bool Validate(size_t size) const
        {
            size_t consumed = sizeof(*this);
            auto child = First();
            for (uint32_t i = 0; i < Count; ++i)
            {
                if (consumed >= size || !child.Validate()) return false;
                consumed += child.Address->Size();
                child.Address = child.Address->Next();
            }
            return consumed == size;
        }
    };

    template<const Interpreter *Owner>
    struct Operation_Group
    {
        const Operation_GroupConfig<Owner> &_config;

        OperationArchitecture::OperationSignature OperationSignature() const
        {
            OperationArchitecture::OperationSignature shared;
            auto child = _config.First();
            for (uint32_t i = 0; i < _config.Count; ++i)
            {
                shared = shared.Merge(child.OperationSignature());
                if (!shared.Valid()) return shared;
                child.Address = child.Address->Next();
            }
            return shared;
        }

        bool Initialize() const
        {
            auto child = _config.First();
            for (uint32_t i = 0; i < _config.Count; ++i)
            {
                if (!child.Initialize()) return false;
                child.Address = child.Address->Next();
            }
            return true;
        }

        void Execute(Variable **args) const
        {
            auto child = _config.First();
            for (uint32_t i = 0; i < _config.Count; ++i)
            {
                const auto *next = child.Address->Next();
                child.Execute(args);
                child.Address = next;
            }
        }
    };
}
