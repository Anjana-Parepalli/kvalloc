#pragma once

#include "KVAlloc/types.hpp"

/**
 * Later, benchmark the performance difference between retaining request_id and removing request_id.
 */

enum class EventType {
    Arrival = 0, 
    Completion = 1
};

struct Event {
    RequestID request_id;
    std::size_t workload_index;
    EventType type;
    TimeStep time;
};

struct EventCompare {
    bool operator()(const Event& a, const Event& b) const {
        /**
         * This is the comparator for the priority queue of events.
         * The comparator determines which elements come after others in the priority ordering.
         * 
         * By default, std::priority_queue uses a max heap with the comparator 'less'. 
         * This means that smaller elements have less priority than larger elements. We want the opposite functionality for events.
         * 
         * Therefore, this function returns true if event 'a' has less priority than event 'b'.
         */

        // The event with the earliest time takes precedence
        if (a.time != b.time) {
            return a.time > b.time;
        }

        // Completion events take precedence over arrival events at the same time unit
        if (a.type != b.type) {
            return a.type < b.type;
        }

        // The final tie breaker is request ID - lower request IDs take precedence
        return a.request_id > b.request_id;
    }
};