#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

using RequestID = std::uint64_t;

struct RequestAllocation {
    std::vector<std::size_t> blocks;
    std::size_t request_size;
};

class PagedAllocator {
private:
    std::size_t capacity;
    std::size_t block_size;
    std::size_t num_blocks;
    std::vector<std::size_t> free_blocks;
    std::unordered_map<RequestID, RequestAllocation> allocations;

public:
    PagedAllocator(std::size_t capacity, std::size_t block_size);

    std::size_t get_num_blocks() const;

    bool allocate(RequestID request_id, std::size_t size);
    bool deallocate(RequestID request_id);

    double get_utilization() const;
    double get_internal_fragmentation() const;
};