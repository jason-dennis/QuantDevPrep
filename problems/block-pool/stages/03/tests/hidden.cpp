#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>
#include <random>
#include <vector>

#include "block_pool.h"
#include "test.h"

namespace {
bool no_memory = false;
int alive = 0;
}

void* operator new(std::size_t size) {
    if (no_memory) throw std::bad_alloc();
    ++alive;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
    if (p) --alive;
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }

TEST(NoMemoryLeft) {
    const int before = alive;
    {
        BlockPool pool(16, 4, true);
        void* blocks[9];
        for (int i = 0; i < 8; ++i) blocks[i] = pool.allocate();
        for (int i = 0; i < 3; ++i) {
            bool thrown = false;
            no_memory = true;
            try {
                pool.allocate();
            } catch (const std::bad_alloc&) {
                thrown = true;
            }
            no_memory = false;
            CHECK(thrown);
            CHECK_EQ(pool.capacity(), 8u);
            CHECK_EQ(pool.free_count(), 0u);
        }
        pool.deallocate(blocks[3]);
        CHECK(pool.allocate() == blocks[3]);
        blocks[8] = pool.allocate();
        CHECK(blocks[8] != nullptr);
        CHECK_EQ(pool.capacity(), 16u);
    }
    CHECK_EQ(alive, before);
}

TEST(WithoutGrowing) {
    BlockPool pool(16, 1);
    CHECK_EQ(pool.capacity(), 1u);
    pool.allocate();
    CHECK(pool.allocate() == nullptr);
    CHECK_EQ(pool.capacity(), 1u);
}

TEST(NoOverlapWhileGrowing) {
    std::mt19937 random(2);
    BlockPool pool(20, 3, true);
    std::vector<std::pair<unsigned char*, unsigned char>> used;
    std::size_t capacity = 3;
    for (int i = 0; i < 20'000; ++i) {
        if (random() % 9 < 5) {
            if (used.size() == capacity) capacity *= 2;
            auto* block = static_cast<unsigned char*>(pool.allocate());
            const auto value = static_cast<unsigned char>(random());
            std::memset(block, value, 20);
            used.emplace_back(block, value);
        } else if (!used.empty()) {
            std::swap(used[random() % used.size()], used.back());
            const auto [block, value] = used.back();
            for (int k = 0; k < 20; ++k) CHECK_EQ(block[k], value);
            pool.deallocate(block);
            used.pop_back();
        }
        CHECK_EQ(pool.capacity(), capacity);
        CHECK_EQ(pool.free_count(), capacity - used.size());
    }
}
