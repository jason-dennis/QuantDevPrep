#include <cstdint>
#include <memory>
#include <thread>

#include "spsc_queue.h"
#include "test.h"

TEST(FirstInFirstOut) {
    SpscQueue<int> q(3);
    CHECK_EQ(q.capacity(), 3u);
    CHECK(!q.try_pop().has_value());
    for (int i = 1; i <= 3; ++i) CHECK(q.try_push(int{i}));
    CHECK(!q.try_push(4));
    CHECK_EQ(q.try_pop(), 1);
    CHECK(q.try_push(4));
    for (int i = 2; i <= 4; ++i) CHECK_EQ(q.try_pop(), i);
    CHECK(!q.try_pop().has_value());
}

TEST(FailedPushKeepsTheValue) {
    SpscQueue<std::unique_ptr<int>> q(1);
    CHECK(q.try_push(std::make_unique<int>(1)));
    auto second = std::make_unique<int>(2);
    CHECK(!q.try_push(std::move(second)));
    CHECK(second != nullptr);
    CHECK_EQ(**q.try_pop(), 1);
}

TEST(TwoThreads) {
    SpscQueue<std::uint64_t> q(100);
    constexpr std::uint64_t kCount = 200'000;
    std::thread producer([&] {
        for (std::uint64_t i = 0; i < kCount; ++i)
            while (!q.try_push(std::uint64_t{i})) std::this_thread::yield();
    });
    std::uint64_t wrong = 0;
    for (std::uint64_t i = 0; i < kCount; ++i) {
        std::optional<std::uint64_t> v;
        while (!(v = q.try_pop())) std::this_thread::yield();
        if (*v != i) ++wrong;
    }
    producer.join();
    CHECK_EQ(wrong, 0u);
}
