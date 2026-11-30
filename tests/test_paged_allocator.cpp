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

int main() {
    test_constructor();
    test_basic_allocation();
    test_duplicate_request();
    test_zero_size_allocation();
    test_insufficient_blocks();
    test_non_divisible_capacity();
    test_zero_capacity();
    test_capacity_smaller_than_block();

    std::cout << "All paged allocator tests passed!\n";
    return 0;
}