#pragma once

#include <cstdint>

namespace OperationArchitecture
{
    template<bool Level>
    struct Operation_Edge
    {
        // The first sample establishes the level without synthesizing an edge.
        int8_t _previous = -1;

        bool Execute(bool input)
        {
            const bool edge = _previous == !Level && input == Level;
            _previous = input;
            return edge;
        }
    };

    using Operation_RisingEdge = Operation_Edge<true>;
    using Operation_FallingEdge = Operation_Edge<false>;
}
