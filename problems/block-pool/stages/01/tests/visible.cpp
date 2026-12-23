#include <cstddef>
#include <cstdint>
#include <cstring>

#include "block_pool.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    BlockPool pool(24, 2);
    CHECK_EQ(pool.free_count(), 2u);
    void* a = pool.allocate();
    void* b = pool.allocate();
    CHECK(a != nullptr && b != nullptr && a != b);
    CHECK(pool.allocate() == nullptr);
    pool.deallocate(a);
    CHECK_EQ(pool.free_count(), 1u);
    CHECK(pool.allocate() == a);
    pool.deallocate(nullptr);
    CHECK_EQ(pool.free_count(), 0u);
}

TEST(EveryBlockIsAligned) {
    for (std::size_t size = 1; size < 70; ++size) {
        BlockPool pool(size, 5);
        while (void* block = pool.allocate()) {
            CHECK_EQ(reinterpret_cast<std::uintptr_t>(block) % alignof(std::max_align_t), 0u);
            std::memset(block, 0xff, size);
        }
    }
}
