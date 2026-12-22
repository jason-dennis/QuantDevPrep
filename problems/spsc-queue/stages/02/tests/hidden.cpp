#include <cstdint>
#include <memory>
#include <span>
#include <thread>
#include <vector>

#include "spsc_queue.h"
#include "test.h"

TEST(ValuesThatDoNotFitAreNotTouched) {
    SpscQueue<std::unique_ptr<int>> q(2);
    std::vector<std::unique_ptr<int>> in;
    for (int i = 0; i < 4; ++i) in.push_back(std::make_unique<int>(i));
    CHECK_EQ(q.push_some(in), 2u);
    CHECK(in[1] == nullptr);
    CHECK(in[2] != nullptr);
    CHECK(in[3] != nullptr);
}

TEST(EmptyGroups) {
    SpscQueue<int> q(2);
    CHECK_EQ(q.push_some({}), 0u);
    CHECK(q.try_push(1));
    CHECK_EQ(q.pop_some({}), 0u);
    CHECK_EQ(q.try_pop(), 1);
}

TEST(TwoThreadsWithDifferentGroups) {
    SpscQueue<std::uint64_t> q(37);
    constexpr std::uint64_t kCount = 300'000;
    std::thread producer([&] {
        std::uint64_t next = 0;
        while (next < kCount) {
            std::vector<std::uint64_t> group;
            for (std::uint64_t i = 0; i < 1 + next % 17 && next + i < kCount; ++i)
                group.push_back(next + i);
            const std::size_t sent = q.push_some(group);
            if (sent == 0) std::this_thread::yield();
            next += sent;
        }
    });
    std::uint64_t expected = 0;
    std::uint64_t wrong = 0;
    std::vector<std::uint64_t> out(23);
    while (expected < kCount) {
        const std::size_t got = q.pop_some(std::span(out).first(1 + expected % 23));
        if (got == 0) std::this_thread::yield();
        for (std::size_t i = 0; i < got; ++i)
            if (out[i] != expected++) ++wrong;
    }
    producer.join();
    CHECK_EQ(wrong, 0u);
    CHECK(!q.try_pop().has_value());
}
