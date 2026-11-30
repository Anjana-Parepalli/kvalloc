#include "KVAlloc/paged_allocator.hpp"
#include <stdexcept>

PagedAllocator::PagedAllocator(std::size_t capacity, std::size_t block_size) : capacity(capacity), block_size(block_size) {
    if (block_size == 0) {
        throw std::invalid_argument("Block size cannot be zero.");
    }

    num_blocks = capacity/block_size;

    free_blocks = std::vector<std::size_t>(num_blocks);

    for (std::size_t i = 0; i < num_blocks; i++) {
        free_blocks[i] = i;
    }
}

std::size_t PagedAllocator::get_num_blocks() const {
    return num_blocks;
}

bool PagedAllocator::allocate(RequestID request_id, std::size_t size) {
    // Check whether the request ID already exists
    if (allocations.find(request_id) != allocations.end()) {
        // Reject duplicate request IDs
        return false;
    }

    // Reject trivial (zero size) allocations
    if (size == 0) {
        return false;
    }

    // Compute the number of blocks required
    std::size_t num_blocks_required = size/block_size + (size % block_size != 0);

    // Check if there are enough remaining free blocks
    if (num_blocks_required > free_blocks.size()) {
        return false;
    }

    // Use the prepare-and-commit approach to avoid partial modification of memory state in case of errors
    std::vector<std::size_t> temp_blocks;
    temp_blocks.reserve(num_blocks_required);

    for (std::size_t i = 0; i < num_blocks_required; i++) {
        // Read rather than modify the free_blocks vector
        temp_blocks.push_back(free_blocks[(free_blocks.size() - 1) - i]);
    }

    // Commit the allocation and the modification of free_blocks
    allocations.emplace(request_id, RequestAllocation{std::move(temp_blocks), size});

    for (std::size_t i = 0; i < num_blocks_required; i++) {
        free_blocks.pop_back();
    }

    return true;
}

bool PagedAllocator::deallocate(RequestID request_id) {
    // Use an iterator to access the request ID's allocated memory
    auto it = allocations.find(request_id);

    // Check if the allocated memory region even exists
    if (it == allocations.end()) {
        return false;
    }

    const auto& blocks = it->second.blocks;

    // Prepare-and-commit by reserving space (preparing), then inserting blocks into free_blocks and erasing the allocation (committing)
    free_blocks.reserve(free_blocks.size() + blocks.size());
    free_blocks.insert(free_blocks.end(), blocks.begin(), blocks.end());

    allocations.erase(it);

    return true;
}

double PagedAllocator::get_utilization() const {
    // Check if capacity is zero
    if (capacity == 0) {
        return 0.0;
    }

    std::size_t total_allocated_space = 0;

    for (auto it = allocations.begin(); it != allocations.end(); it++) {
        const auto& allocation = it->second;

        std::size_t allocated_space = allocation.blocks.size() * block_size;
        total_allocated_space += allocated_space;
    }

    return static_cast<double> (total_allocated_space)/capacity;
}

double PagedAllocator::get_internal_fragmentation() const {
    // Check if capacity is zero
    if (capacity == 0) {
        return 0.0;
    }

    std::size_t total_unused_space = 0;
    std::size_t total_allocated_space = 0;

    for (auto it = allocations.begin(); it != allocations.end(); it++) {
        const auto& allocation = it->second;

        std::size_t allocated_space = allocation.blocks.size() * block_size;
        std::size_t unused_space = allocated_space - allocation.request_size;

        total_allocated_space += allocated_space;
        total_unused_space += unused_space;
    }

    // The final result becomes NaN if total_unused_space = 0
    if (total_allocated_space == 0) {
        return 0.0;
    }

    return static_cast<double> (total_unused_space)/total_allocated_space * 100;
}