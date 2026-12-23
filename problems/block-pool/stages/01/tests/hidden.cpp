#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>
#include <random>
#include <vector>

#include "block_pool.h"
#include "test.h"

namespace {
int allocations = 0;
}

void* operator new(std::size_t size) {
    ++allocations;
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST(OnlyOneCallOfNew) {
    const int before = allocations;
    int after = 0;
    {
        BlockPool pool(40, 1'000);
        void* blocks[1'000];
        for (int round = 0; round < 3; ++round) {
            for (void*& b : blocks) b = pool.allocate();
            for (void* b : blocks) pool.deallocate(b);
        }
        after = allocations;
    }
    CHECK_EQ(after - before, 1);
}

TEST(LastOneFirst) {
    BlockPool pool(8, 4);
    void* a = pool.allocate();
    void* b = pool.allocate();
    void* c = pool.allocate();
    pool.deallocate(b);
    pool.deallocate(c);
    pool.deallocate(a);
    CHECK(pool.allocate() == a);
    CHECK(pool.allocate() == c);
    CHECK(pool.allocate() == b);
    CHECK(pool.allocate() != nullptr);
    CHECK(pool.allocate() == nullptr);
}

TEST(EmptyPool) {
    BlockPool pool(16, 0);
    CHECK(pool.allocate() == nullptr);
    CHECK_EQ(pool.free_count(), 0u);
}

TEST(BlocksInUseDoNotChange) {
    std::mt19937 random(1);
    for (const std::size_t size : {1u, 7u, 8u, 33u, 100u}) {
        BlockPool pool(size, 50);
        std::vector<std::pair<unsigned char*, unsigned char>> used;
        for (int i = 0; i < 5'000; ++i) {
            if (random() % 2) {
                auto* block = static_cast<unsigned char*>(pool.allocate());
                CHECK_EQ(block == nullptr, used.size() == 50);
                if (!block) continue;
                const auto value = static_cast<unsigned char>(random());
                std::memset(block, value, size);
                used.emplace_back(block, value);
            } else if (!used.empty()) {
                std::swap(used[random() % used.size()], used.back());
                const auto [block, value] = used.back();
                for (std::size_t k = 0; k < size; ++k) CHECK_EQ(block[k], value);
                pool.deallocate(block);
                used.pop_back();
            }
            CHECK_EQ(pool.free_count(), 50 - used.size());
        }
    }
}

TEST(TheConstructorDoesNotVisitTheBlocks) {
    std::size_t sum = 0;
    for (int i = 0; i < 20'000; ++i) {
        BlockPool pool(64, 20'000);
        sum += pool.allocate() != nullptr;
    }
    CHECK_EQ(sum, 20'000u);
}
