#pragma once

// A free block of the pool. The link is stored in the block itself.
struct Block {
    Block* next = nullptr;
    char unused[56] = {};
};
