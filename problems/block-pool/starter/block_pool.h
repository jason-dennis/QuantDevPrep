#pragma once
#include <cstddef>

class BlockPool {
public:
    // block_count blocks with block_size bytes each
    BlockPool(std::size_t block_size, std::size_t block_count) {
        (void)block_size;
        (void)block_count;
    }

    // A free block, or nullptr if there is none
    void* allocate() { return nullptr; }

    void deallocate(void* block) { (void)block; }

    std::size_t free_count() const { return 0; }
};
