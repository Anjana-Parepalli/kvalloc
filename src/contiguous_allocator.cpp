#include "KVAlloc/contiguous_allocator.hpp"

ContiguousAllocator::ContiguousAllocator(std::size_t capacity) : capacity(capacity) {
    if (capacity > 0) {
        free_regions.push_back(Region{0, capacity});
    }
}

bool ContiguousAllocator::allocate(RequestID request_id, std::size_t size) {
    // Check whether the request ID already exists
    if (allocations.find(request_id) != allocations.end()) {
        // Reject duplicate request IDs
        return false;
    }

    // Reject trivial (zero size) allocations
    if (size == 0) {
        return false;
    }

    // Iterate over all free regions
    // Allocate memory based on first fit
    for (std::size_t i = 0; i < free_regions.size(); i++) {
        auto& region = free_regions[i];

        if (region.length >= size) {
            // Create the allocated region
            allocations.insert({request_id, Region{region.start, size}});

            // Update the free region's parameters
            region.start += size;
            region.length -= size;

            // Check if the free region's been completely consumed
            if (region.length == 0) {
                // Remove the free region
                free_regions.erase(free_regions.begin() + i);
            }

            // Update the amount of allocated memory
            allocated_memory += size;

            return true;
        }
    }

    // Not enough contiguous free memory space
    return false;
}

bool ContiguousAllocator::deallocate(RequestID request_id) {
    auto it = allocations.find(request_id);

    // Check if the allocated memory region even exists
    if (it == allocations.end()) {
        return false;
    }

    Region alloc_region = it->second;

    // Get the bounds of the allocated region
    std::size_t alloc_start = alloc_region.start;
    std::size_t alloc_end = alloc_start + alloc_region.length;

    // Potentially coalesce adjacent free regions into one free region by tracking bounds
    std::size_t free_start = alloc_start;
    std::size_t free_end = alloc_end;

    // Track the insert position for the freed region
    std::size_t insert_idx = 0;

    // Iterate over the already existing free regions
    for (std::size_t i = 0; i < free_regions.size(); i++) {
        Region& curr_region = free_regions[i];

        // Get the bounds of the current free region
        std::size_t curr_start = curr_region.start;
        std::size_t curr_end = curr_start + curr_region.length;

        // Check if the current free region is directly before the previously allocated region
        if (curr_end == alloc_start) {
            // Coalesce the free regions
            free_start = curr_start;
            free_regions.erase(free_regions.begin() + i);
            i--;

            continue;
        }

        if (curr_start < alloc_start) {
            insert_idx = i + 1;
        }

        // Check if the current free region is directly after the previously allocated region
        if (curr_start == alloc_end) {
            // Coalesce the free regions
            free_end = curr_end;
            free_regions.erase(free_regions.begin() + i);

            break;
        }
    }

    // Update the previously allocated region as free
    free_regions.insert(free_regions.begin() + insert_idx, Region{free_start, free_end - free_start});
    allocations.erase(request_id);

    // Update the amount of allocated memory
    allocated_memory -= alloc_end - alloc_start;

    return true;
}

double ContiguousAllocator::get_utilization() const {
    // Check if capacity is zero
    if (capacity == 0) {
        return 0.0;
    }

    return static_cast<double>(allocated_memory)/capacity;
}