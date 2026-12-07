#include "KVAlloc/allocator.hpp"
#include "KVAlloc/contiguous_allocator.hpp"
#include "KVAlloc/paged_allocator.hpp"
#include <iostream>

static_assert(Allocator<ContiguousAllocator>);
static_assert(Allocator<PagedAllocator>);

static_assert(!Allocator<int>);
static_assert(!Allocator<double>);

struct IncompleteAllocator {
    bool allocate(RequestID, std::size_t);
    bool deallocate(RequestID);
};

static_assert(!Allocator<IncompleteAllocator>);

struct IncorrectReturnTypeAllocator {
    void allocate(RequestID, std::size_t);
    bool deallocate(RequestID);
    double get_utilization() const;
};

static_assert(!Allocator<IncorrectReturnTypeAllocator>);

struct NonConstUtilizationAllocator {
    bool allocate(RequestID, std::size_t);
    bool deallocate(RequestID);
    double get_utilization();
};

static_assert(!Allocator<NonConstUtilizationAllocator>);

int main() {
    std::cout << "All compile-time allocator concept assertions passed!" << std::endl;

    return 0;
}