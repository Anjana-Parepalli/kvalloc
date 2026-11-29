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