#pragma once

#include "KVAlloc/types.hpp"
#include "KVAlloc/allocator.hpp"
#include "KVAlloc/event.hpp"
#include "KVAlloc/request.hpp"
#include <span>
#include <queue>
#include <vector>
#include <utility>

template <Allocator A>
class Simulator {
private:
    A& allocator;
    std::priority_queue<Event, std::vector<Event>, EventCompare> event_queue;
    TimeStep current_time{0};

    void initialize_events(std::span<const Request> workload) {
        // Use a vector to store events - heapify this after for bottom-up heap construction
        // Bottom-up heap construction takes O(n) time, top-down heap construction takes O(n * log(n)) time
        std::vector<Event> events;
        events.reserve(workload.size());

        for (std::size_t i = 0; i < workload.size(); i++) {
            const Request& request = workload[i];

            // Create an arrival event for each request in the workload
            Event event{
                .request_id = request.id, 
                .workload_index = i, 
                .type = EventType::Arrival, 
                .time = request.arrival_time
            };

            events.push_back(event);
        }

        // Heapify the vector
        event_queue = decltype(event_queue) {EventCompare{}, std::move(events)};
    }

public:
    explicit Simulator(A& allocator) : allocator(allocator) {
        
    }

    void run(std::span<const Request> workload) {
        initialize_events(workload);
    }
};