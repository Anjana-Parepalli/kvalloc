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

    events.push({1, EventType::Arrival, 10});
    events.push({2, EventType::Arrival, 2});
    events.push({3, EventType::Arrival, 5});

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

    events.push({1, EventType::Arrival, 5});
    events.push({2, EventType::Completion, 5});

    assert(events.top().type == EventType::Completion);
    events.pop();

    assert(events.top().type == EventType::Arrival);
}

void test_time_precedes_type() {
    EventQueue events;

    events.push({1, EventType::Completion, 10});
    events.push({2, EventType::Arrival, 2});

    assert(events.top().request_id == 2);
    events.pop();

    assert(events.top().request_id == 1);
}

void test_request_id_tie_breaker() {
    EventQueue events;

    events.push({3, EventType::Arrival, 5});
    events.push({1, EventType::Arrival, 5});
    events.push({2, EventType::Arrival, 5});

    for (RequestID id = 1; id <= 3; ++id) {
        assert(events.top().request_id == id);
        events.pop();
    }

    assert(events.empty());
}

void test_identical_events() {
    EventCompare compare;

    const Event a{1, EventType::Arrival, 5};
    const Event b{1, EventType::Arrival, 5};

    assert(!compare(a, a));
    assert(!compare(a, b));
    assert(!compare(b, a));
}

void test_mixed_events() {
    EventQueue events;

    events.push({3, EventType::Arrival, 5});
    events.push({2, EventType::Arrival, 2});
    events.push({1, EventType::Completion, 5});
    events.push({1, EventType::Arrival, 5});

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

int main() {
    test_chronological_order();
    test_completion_priority();
    test_time_precedes_type();
    test_request_id_tie_breaker();
    test_identical_events();
    test_mixed_events();

    std::cout << "All 6 event tests passed!\n";
    return 0;
}