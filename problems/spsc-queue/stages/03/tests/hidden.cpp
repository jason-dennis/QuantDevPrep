#include <array>
#include <cstdint>
#include <thread>

#include "spsc_queue.h"
#include "test.h"

namespace {
struct Block {
    std::array<std::uint64_t, 32> words{};
};
}  // namespace

TEST(MixedWithTheOtherFunctions) {
    SpscQueue<int> q(4);
    *q.claim() = 1;
    q.publish();
    CHECK(q.try_push(2));
    std::array<int, 1> three{3};
    CHECK_EQ(q.push_some(three), 1u);
    CHECK_EQ(*q.front(), 1);
    q.pop();
    CHECK_EQ(q.try_pop(), 2);
    CHECK_EQ(*q.front(), 3);
}

TEST(TwoThreadsNeverSeeHalfABlock) {
    SpscQueue<Block> q(8);
    constexpr std::uint64_t kCount = 50'000;
    std::thread producer([&] {
        for (std::uint64_t i = 1; i <= kCount; ++i) {
            Block* b;
            while (!(b = q.claim())) std::this_thread::yield();
            b->words.fill(i);
            q.publish();
        }
    });
    std::uint64_t wrong = 0;
    for (std::uint64_t i = 1; i <= kCount; ++i) {
        const Block* b;
        while (!(b = q.front())) std::this_thread::yield();
        for (const std::uint64_t w : b->words)
            if (w != i) ++wrong;
        q.pop();
    }
    producer.join();
    CHECK_EQ(wrong, 0u);
}
