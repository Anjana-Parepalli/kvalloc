#include "KVAlloc/event.hpp"
#include <cassert>
#include <iostream>
#include <queue>
#include <vector>

using EventQueue = std::priority_queue<
    Event,
    std::vector<Event>,
    EventCompare
>;

void test_chronological_order() {
    EventQueue events;

    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 10});
    events.push({.request_id = 2, .workload_index = 0, .type = EventType::Arrival, .time = 2});
    events.push({.request_id = 3, .workload_index = 1, .type = EventType::Arrival, .time = 5});

    assert(events.top().time == 2);
    events.pop();

    assert(events.top().time == 5);
    events.pop();

    assert(events.top().time == 10);
    events.pop();

    assert(events.empty());
}

void test_completion_priority() {
    EventQueue events;

    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 5});
    events.push({.request_id = 2, .workload_index = 0, .type = EventType::Completion, .time = 5});

    assert(events.top().type == EventType::Completion);
    events.pop();

    assert(events.top().type == EventType::Arrival);
}

void test_time_precedes_type() {
    EventQueue events;

    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Completion, .time = 10});
    events.push({.request_id = 2, .workload_index = 0, .type = EventType::Arrival, .time = 2});

    assert(events.top().request_id == 2);
    events.pop();

    assert(events.top().request_id == 1);
}

void test_request_id_tie_breaker() {
    EventQueue events;

    events.push({.request_id = 3, .workload_index = 1, .type = EventType::Arrival, .time = 5});
    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 5});
    events.push({.request_id = 2, .workload_index = 0, .type = EventType::Arrival, .time = 5});

    for (RequestID id = 1; id <= 3; ++id) {
        assert(events.top().request_id == id);
        events.pop();
    }

    assert(events.empty());
}

void test_identical_events() {
    EventCompare compare;

    const Event a{.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 5};
    const Event b{.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 5};

    assert(!compare(a, a));
    assert(!compare(a, b));
    assert(!compare(b, a));
}

void test_mixed_events() {
    EventQueue events;

    events.push({.request_id = 3, .workload_index = 1, .type = EventType::Arrival, .time = 5});
    events.push({.request_id = 2, .workload_index = 0, .type = EventType::Arrival, .time = 2});
    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Completion, .time = 5});
    events.push({.request_id = 1, .workload_index = 2, .type = EventType::Arrival, .time = 5});

    assert(events.top().request_id == 2);
    events.pop();

    assert(events.top().request_id == 1);
    assert(events.top().type == EventType::Completion);
    events.pop();

    assert(events.top().request_id == 1);
    assert(events.top().type == EventType::Arrival);
    events.pop();

    assert(events.top().request_id == 3);
    events.pop();

    assert(events.empty());
}

void test_workload_index_preserved() {
    EventQueue events;
    events.push({.request_id = 107, .workload_index = 0,
                 .type = EventType::Arrival, .time = 5});
    events.push({.request_id = 42, .workload_index = 1,
                 .type = EventType::Arrival, .time = 5});

    assert(events.top().request_id == 42);
    assert(events.top().workload_index == 1);
    events.pop();

    assert(events.top().request_id == 107);
    assert(events.top().workload_index == 0);
    events.pop();
    assert(events.empty());
}

void test_workload_index_not_ordering_key() {
    EventCompare compare;
    // Synthetic events: only the workload index differs.
    const Event a{.request_id = 42, .workload_index = 0,
                  .type = EventType::Arrival, .time = 5};
    const Event b{.request_id = 42, .workload_index = 9,
                  .type = EventType::Arrival, .time = 5};

    assert(!compare(a, b));
    assert(!compare(b, a));
}

int main() {
    test_chronological_order();
    test_completion_priority();
    test_time_precedes_type();
    test_request_id_tie_breaker();
    test_identical_events();
    test_mixed_events();

    test_workload_index_preserved();
    test_workload_index_not_ordering_key();

    std::cout << "All event tests passed!" << std::endl;

    return 0;
}