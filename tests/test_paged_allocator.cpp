#include "KVAlloc/paged_allocator.hpp"

#include <cassert>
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
    

    std::cout << "All paged allocator tests passed!\n";
    return 0;
}