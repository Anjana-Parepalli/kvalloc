#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

using RequestID = std::uint64_t;

struct Region {
    std::size_t start;
    std::size_t length;
};

class ContiguousAllocator {
private:
    std::size_t capacity;
    std::size_t allocated_memory = 0;
    std::vector<Region> free_regions;
    std::unordered_map<RequestID, Region> allocations;

public:
    explicit ContiguousAllocator(std::size_t capacity);

    bool allocate(RequestID request_id, std::size_t size);
    bool deallocate(RequestID request_id);

    double get_utilization() const;
};