#pragma once

#include "KVAlloc/types.hpp"
#include "KVAlloc/allocator.hpp"
#include "KVAlloc/event.hpp"
#include "KVAlloc/request.hpp"
#include <stdexcept>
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
        // Realistically, since we don't know all events ahead of time, we would use top-down heap construction
        // Bottom-up heap construction is merely an optimization for discrete event simulation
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

    void handle_arrival(const Event& event, std::span<const Request> workload) {
        const Request& request = workload[event.workload_index];

        if (allocator.allocate(event.request_id, request.memory_required)) {
            // Memory allocation succeeded, so schedule the corresponding completion event
            Event completion_event{
                .request_id = event.request_id, 
                .workload_index = event.workload_index, 
                .type = EventType::Completion, 
                .time = event.time + request.duration
            };

            // We removed an allocation event to make space for a completion event
            // event_queue never exceeds its reserved size, so it's safe to push the completion event
            // Simulator state will never be compromised by pushing the completion event
            event_queue.push(completion_event);
        }
    }

    void handle_completion(const Event& event) {
        // Deallocate the request's memory
        if (!allocator.deallocate(event.request_id)) {
            throw std::logic_error("Memory deallocation failed.");
        }
    }

public:
    explicit Simulator(A& allocator) : allocator(allocator) {
        
    }

    void run(std::span<const Request> workload) {
        initialize_events(workload);

        while (!event_queue.empty()) {
            // Extract the highest priority event
            const Event event = event_queue.top();
            event_queue.pop();

            // Update the simulated time to the event's time
            current_time = event.time;

            switch (event.type) {
                case EventType::Arrival:
                    handle_arrival(event, workload);
                    break;

                case EventType::Completion:
                    handle_completion(event);
                    break;
            }
        }
    }
};