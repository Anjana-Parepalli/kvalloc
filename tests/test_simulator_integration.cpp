#include "KVAlloc/types.hpp"
#include "KVAlloc/allocator.hpp"
#include "KVAlloc/contiguous_allocator.hpp"
#include "KVAlloc/paged_allocator.hpp"
#include "KVAlloc/request.hpp"
#include "KVAlloc/simulator.hpp"
#include <array>
#include <cassert>
#include <span>

template <Allocator A>
void verify_simulation(A& allocator, std::span<const Request> workload, std::size_t usable_capacity) {
    // Allocator is initially empty
    assert(allocator.get_utilization() == 0.0);

    Simulator simulator(allocator);

    simulator.run(workload);

    // Utilization is zero after processing the workload
    assert(allocator.get_utilization() == 0.0);

    // Attempt a full-usable-capacity allocation and then deallocation
    constexpr RequestID probe_request_id{42};

    const bool allocated = allocator.allocate(probe_request_id, usable_capacity);
    assert(allocated);

    const bool deallocated = allocator.deallocate(probe_request_id);
    assert(deallocated);

    // Utilization is zero after full-capacity deallocation
    assert(allocator.get_utilization() == 0.0);
}

void test_overlapping_requests() {
    // Fixed workload known at compile-time
    constexpr std::array<Request, 3> workload = {
        Request{
            .id = 1, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }, 
        Request{
            .id = 2, 
            .arrival_time = 2, 
            .memory_required = 50, 
            .duration = 6
        }, 
        Request{
            .id = 3, 
            .arrival_time = 5, 
            .memory_required = 30, 
            .duration = 4
        }
    };

    ContiguousAllocator contiguous_allocator(100);
    verify_simulation(contiguous_allocator, workload, 100);

    PagedAllocator paged_allocator(100, 10);
    verify_simulation(paged_allocator, workload, 100);
}

int main() {
    test_overlapping_requests();

    return 0;
}