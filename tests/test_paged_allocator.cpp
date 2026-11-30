#include "KVAlloc/paged_allocator.hpp"

#include <cassert>
#include <cmath>
#include <stdexcept>
#include <iostream>

void test_constructor() {
    PagedAllocator a(100, 16);
    assert(a.get_num_blocks() == 6);

    PagedAllocator b(128, 16);
    assert(b.get_num_blocks() == 8);

    PagedAllocator c(0, 16);
    assert(c.get_num_blocks() == 0);

    PagedAllocator d(8, 16);
    assert(d.get_num_blocks() == 0);

    bool threw = false;

    try {
        PagedAllocator invalid(100, 0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }

    assert(threw);
}

void test_basic_allocation() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 35));
    assert(allocator.allocate(2, 64));

    // Only one block remains.
    assert(!allocator.allocate(3, 32));

    // The remaining block can be allocated.
    assert(allocator.allocate(3, 16));
}

void test_duplicate_request() {
    PagedAllocator allocator(64, 16);

    assert(allocator.allocate(1, 20));
    assert(!allocator.allocate(1, 10));

    // Duplicate allocation must not consume blocks.
    assert(allocator.allocate(2, 32));
}

void test_zero_size_allocation() {
    PagedAllocator allocator(64, 16);

    assert(!allocator.allocate(1, 0));
    assert(allocator.allocate(1, 64));
}

void test_insufficient_blocks() {
    PagedAllocator allocator(64, 16);

    assert(!allocator.allocate(1, 65));

    // Failed allocation must not consume memory.
    assert(allocator.allocate(1, 64));
}

void test_non_divisible_capacity() {
    PagedAllocator allocator(100, 16);

    // Six complete blocks = 96 usable units.
    assert(allocator.allocate(1, 96));

    // Four remaining memory units are unusable.
    assert(!allocator.allocate(2, 1));
}

void test_zero_capacity() {
    PagedAllocator allocator(0, 16);

    assert(!allocator.allocate(1, 1));
}

void test_capacity_smaller_than_block() {
    PagedAllocator allocator(8, 16);

    assert(!allocator.allocate(1, 1));
}

void test_deallocate_nonexistent() {
    PagedAllocator allocator(128, 16);

    assert(!allocator.deallocate(1));
}

void test_deallocate_single_request() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 128));
    assert(allocator.deallocate(1));

    // All eight blocks should be available again.
    assert(allocator.allocate(2, 128));
}

void test_double_deallocation() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 35));
    assert(allocator.deallocate(1));

    assert(!allocator.deallocate(1));
}

void test_deallocate_one_of_multiple_requests() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 48)); // 3 blocks
    assert(allocator.allocate(2, 64)); // 4 blocks

    // Only one block remains.
    assert(!allocator.allocate(3, 32));

    assert(allocator.deallocate(1));

    // Four blocks now available.
    assert(allocator.allocate(3, 64));

    // Request 2 should still exist.
    assert(!allocator.allocate(2, 16));
}

void test_block_reuse() {
    PagedAllocator allocator(64, 16);

    assert(allocator.allocate(1, 32));
    assert(allocator.allocate(2, 32));

    assert(!allocator.allocate(3, 1));

    assert(allocator.deallocate(1));

    assert(allocator.allocate(3, 32));
}

void test_reuse_request_id() {
    PagedAllocator allocator(64, 16);

    assert(allocator.allocate(1, 20));
    assert(allocator.deallocate(1));

    assert(allocator.allocate(1, 64));
}

void test_arbitrary_deallocation_order() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 32));
    assert(allocator.allocate(2, 48));
    assert(allocator.allocate(3, 48));

    assert(allocator.deallocate(2));
    assert(allocator.deallocate(1));
    assert(allocator.deallocate(3));

    assert(allocator.allocate(4, 128));
}

void test_repeated_allocation_cycles() {
    PagedAllocator allocator(128, 16);

    for (int i = 0; i < 1000; ++i) {
        assert(allocator.allocate(1, 35));
        assert(allocator.allocate(2, 80));

        assert(allocator.deallocate(1));
        assert(allocator.deallocate(2));
    }

    assert(allocator.allocate(3, 128));
}

void test_deallocate_non_divisible_capacity() {
    PagedAllocator allocator(100, 16);

    // Only 96 units are usable.
    assert(allocator.allocate(1, 96));
    assert(allocator.deallocate(1));

    assert(allocator.allocate(2, 96));
    assert(!allocator.allocate(3, 1));
}

void test_deallocate_zero_capacity() {
    PagedAllocator allocator(0, 16);

    assert(!allocator.deallocate(1));
}

void test_deallocation_preserves_other_requests() {
    PagedAllocator allocator(96, 16);

    assert(allocator.allocate(1, 16));
    assert(allocator.allocate(2, 32));
    assert(allocator.allocate(3, 48));

    assert(allocator.deallocate(2));

    // Request 1 and 3 remain allocated.
    assert(!allocator.allocate(1, 16));
    assert(!allocator.allocate(3, 16));

    // Exactly two blocks are free.
    assert(allocator.allocate(4, 32));
    assert(!allocator.allocate(5, 1));
}

// Compare floating-point values with a tolerance.
bool approximately_equal(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

void test_initial_metrics() {
    PagedAllocator allocator(128, 16);

    assert(approximately_equal(allocator.get_utilization(), 0.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

void test_zero_capacity_metrics() {
    PagedAllocator allocator(0, 16);

    assert(approximately_equal(allocator.get_utilization(), 0.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

void test_single_request_metrics() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 35));

    // 3 blocks reserved = 48 units.
    assert(approximately_equal(allocator.get_utilization(), 48.0 / 128.0));

    // 13 units wasted out of 48 reserved.
    assert(approximately_equal(
        allocator.get_internal_fragmentation(),
        (13.0 / 48.0) * 100.0
    ));
}

void test_exact_block_allocation_metrics() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 32));

    assert(approximately_equal(allocator.get_utilization(), 32.0 / 128.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

void test_multiple_request_metrics() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 10)); // 16 reserved, 6 wasted
    assert(allocator.allocate(2, 17)); // 32 reserved, 15 wasted
    assert(allocator.allocate(3, 32)); // 32 reserved, 0 wasted

    // Total reserved = 80.
    assert(approximately_equal(allocator.get_utilization(), 80.0 / 128.0));

    // Total wasted = 21 out of 80.
    assert(approximately_equal(
        allocator.get_internal_fragmentation(),
        (21.0 / 80.0) * 100.0
    ));
}

void test_full_pool_metrics() {
    PagedAllocator allocator(64, 16);

    assert(allocator.allocate(1, 1));
    assert(allocator.allocate(2, 1));
    assert(allocator.allocate(3, 1));
    assert(allocator.allocate(4, 1));

    // All four physical blocks are reserved.
    assert(approximately_equal(allocator.get_utilization(), 1.0));

    // Each block contains only one useful unit.
    assert(approximately_equal(
        allocator.get_internal_fragmentation(),
        (60.0 / 64.0) * 100.0
    ));
}

void test_metrics_after_deallocation() {
    PagedAllocator allocator(128, 16);

    assert(allocator.allocate(1, 35)); // 48 reserved, 13 wasted
    assert(allocator.allocate(2, 16)); // 16 reserved, 0 wasted

    assert(approximately_equal(allocator.get_utilization(), 64.0 / 128.0));
    assert(approximately_equal(
        allocator.get_internal_fragmentation(),
        (13.0 / 64.0) * 100.0
    ));

    assert(allocator.deallocate(1));

    assert(approximately_equal(allocator.get_utilization(), 16.0 / 128.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));

    assert(allocator.deallocate(2));

    assert(approximately_equal(allocator.get_utilization(), 0.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

void test_metrics_after_failed_allocation() {
    PagedAllocator allocator(64, 16);

    assert(allocator.allocate(1, 20)); // 32 reserved, 12 wasted

    const double utilization = allocator.get_utilization();
    const double fragmentation = allocator.get_internal_fragmentation();

    assert(!allocator.allocate(2, 100));
    assert(!allocator.allocate(1, 10));
    assert(!allocator.allocate(3, 0));

    assert(approximately_equal(allocator.get_utilization(), utilization));
    assert(approximately_equal(allocator.get_internal_fragmentation(), fragmentation));
}

void test_non_divisible_capacity_metrics() {
    PagedAllocator allocator(100, 16);

    assert(allocator.allocate(1, 96));

    // 96 of 100 physical units are reserved.
    assert(approximately_equal(allocator.get_utilization(), 0.96));

    // All allocated blocks are completely filled.
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

void test_no_complete_blocks_metrics() {
    PagedAllocator allocator(8, 16);

    assert(!allocator.allocate(1, 1));

    assert(approximately_equal(allocator.get_utilization(), 0.0));
    assert(approximately_equal(allocator.get_internal_fragmentation(), 0.0));
}

int main() {
    test_constructor();
    test_basic_allocation();
    test_duplicate_request();
    test_zero_size_allocation();
    test_insufficient_blocks();
    test_non_divisible_capacity();
    test_zero_capacity();
    test_capacity_smaller_than_block();

    test_deallocate_nonexistent();
    test_deallocate_single_request();
    test_double_deallocation();
    test_deallocate_one_of_multiple_requests();
    test_block_reuse();
    test_reuse_request_id();
    test_arbitrary_deallocation_order();
    test_repeated_allocation_cycles();
    test_deallocate_non_divisible_capacity();
    test_deallocate_zero_capacity();
    test_deallocation_preserves_other_requests();
    
    test_initial_metrics();
    test_zero_capacity_metrics();
    test_single_request_metrics();
    test_exact_block_allocation_metrics();
    test_multiple_request_metrics();
    test_full_pool_metrics();
    test_metrics_after_deallocation();
    test_metrics_after_failed_allocation();
    test_non_divisible_capacity_metrics();
    test_no_complete_blocks_metrics();

    std::cout << "All paged allocator tests passed!\n";
    return 0;
}