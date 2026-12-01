#pragma once

#include "KVAlloc/types.hpp"

struct Request {
    RequestID id;
    TimeStep arrival_time;
    std::size_t memory_required;
    TimeStep duration;
};