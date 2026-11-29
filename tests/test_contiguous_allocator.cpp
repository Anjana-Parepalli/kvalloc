#include "KVAlloc/contiguous_allocator.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

// ---------------- ALLOCATION TESTS ----------------

void test_zero_capacity() {
    ContiguousAllocator allocator(0);

    assert(!allocator.allocate(1, 1));
}

void test_basic_allocation() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 50));

    // All memory is allocated.
    assert(!allocator.allocate(4, 1));
}

void test_exact_capacity() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 100));
    assert(!allocator.allocate(2, 1));
}

void test_oversized_allocation() {
    ContiguousAllocator allocator(100);

    assert(!allocator.allocate(1, 101));

    // Failed allocation must not consume memory.
    assert(allocator.allocate(1, 100));
}

void test_duplicate_request_id() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(!allocator.allocate(1, 30));

    // Duplicate allocation must not consume more memory.
    assert(allocator.allocate(2, 80));
}

void test_zero_size_allocation() {
    ContiguousAllocator allocator(100);

    // Our chosen policy: reject zero-size allocations.
    assert(!allocator.allocate(1, 0));

    // Request ID should still be available.
    assert(allocator.allocate(1, 100));
}

void test_first_fit_allocation() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 20));
    assert(allocator.allocate(4, 30));

    assert(allocator.deallocate(1)); // Free [0, 20)
    assert(allocator.deallocate(3)); // Free [50, 70)

    // First fit should use [0, 15).
    assert(allocator.allocate(5, 15));

    // The remaining [15, 20) is too small.
    // Next 10-unit allocation should use [50, 60).
    assert(allocator.allocate(6, 10));

    // [60, 70) remains available.
    assert(allocator.allocate(7, 10));

    // Only [15, 20) remains free.
    assert(!allocator.allocate(8, 6));
    assert(allocator.allocate(8, 5));
}

void test_fragmentation_allocation_failure() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 30));
    assert(allocator.allocate(2, 40));
    assert(allocator.allocate(3, 30));

    assert(allocator.deallocate(1));
    assert(allocator.deallocate(3));

    // Total free memory = 60.
    // Largest contiguous free region = 30.
    assert(!allocator.allocate(4, 50));

    assert(allocator.allocate(4, 30));
}

void test_allocation_after_failure() {
    ContiguousAllocator allocator(50);

    assert(!allocator.allocate(1, 60));
    assert(allocator.allocate(1, 50));
}

// ---------------- DEALLOCATION TESTS ----------------

void test_deallocate_nonexistent() {
    ContiguousAllocator allocator(100);

    assert(!allocator.deallocate(1));
}

void test_single_deallocation() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 100));
    assert(allocator.deallocate(1));

    assert(allocator.allocate(2, 100));
}

void test_double_deallocation() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.deallocate(1));
    assert(!allocator.deallocate(1));
}

void test_merge_with_previous() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 50));

    assert(allocator.deallocate(1));
    assert(allocator.deallocate(2));

    assert(allocator.allocate(4, 50));
}

void test_merge_with_next() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 50));

    assert(allocator.deallocate(3));
    assert(allocator.deallocate(2));

    assert(allocator.allocate(4, 80));
}

void test_merge_with_both() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 50));

    assert(allocator.deallocate(1));
    assert(allocator.deallocate(3));
    assert(allocator.deallocate(2));

    assert(allocator.allocate(4, 100));
}

void test_reuse_request_id() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 40));
    assert(allocator.deallocate(1));

    assert(allocator.allocate(1, 60));
}

void test_deallocation_order() {
    ContiguousAllocator allocator(100);

    assert(allocator.allocate(1, 20));
    assert(allocator.allocate(2, 30));
    assert(allocator.allocate(3, 50));

    // Deallocate in a non-sequential order.
    assert(allocator.deallocate(2));
    assert(allocator.deallocate(1));
    assert(allocator.deallocate(3));

    // Entire memory should be coalesced.
    assert(allocator.allocate(4, 100));
}

void test_repeated_allocation_cycles() {
    ContiguousAllocator allocator(100);

    for (int i = 0; i < 1000; ++i) {
        assert(allocator.allocate(1, 40));
        assert(allocator.allocate(2, 60));

        assert(allocator.deallocate(1));
        assert(allocator.deallocate(2));
    }

    assert(allocator.allocate(3, 100));
}

void test_utilization() {
    ContiguousAllocator allocator(100);

    assert(allocator.get_utilization() == 0.0);

    assert(allocator.allocate(1, 25));
    assert(allocator.get_utilization() == 0.25);

    assert(allocator.allocate(2, 35));
    assert(allocator.get_utilization() == 0.60);

    assert(allocator.deallocate(1));
    assert(allocator.get_utilization() == 0.35);

    assert(allocator.deallocate(2));
    assert(allocator.get_utilization() == 0.0);
}

void test_zero_capacity_utilization() {
    ContiguousAllocator allocator(0);

    assert(allocator.get_utilization() == 0.0);
}

// ---------------- TEST RUNNER ----------------

int main() {
    test_zero_capacity();
    test_basic_allocation();
    test_exact_capacity();
    test_oversized_allocation();
    test_duplicate_request_id();
    test_zero_size_allocation();
    test_first_fit_allocation();
    test_fragmentation_allocation_failure();
    test_allocation_after_failure();

    test_deallocate_nonexistent();
    test_single_deallocation();
    test_double_deallocation();
    test_merge_with_previous();
    test_merge_with_next();
    test_merge_with_both();
    test_reuse_request_id();
    test_deallocation_order();
    test_repeated_allocation_cycles();

    test_utilization();
    test_zero_capacity_utilization();

    std::cout << "All contiguous allocator tests passed!\n";
    return 0;
}