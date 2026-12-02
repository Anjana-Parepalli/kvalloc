#pragma once

#include "KVAlloc/types.hpp"
#include "KVAlloc/allocator.hpp"
#include "KVAlloc/event.hpp"
#include <queue>
#include <vector>

template <Allocator A>
class Simulator {
private:
    A& allocator;
    std::priority_queue<Event, std::vector<Event>, EventCompare> event_queue;
    TimeStep current_time{0};

public:
    Simulator(A& allocator) : allocator(allocator) {
        
    }
};