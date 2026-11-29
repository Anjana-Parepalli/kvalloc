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

int main() {
    test_constructor();

    std::cout << "All paged allocator tests passed!\n";
    return 0;
}