#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include "spsc_queue.h"
#include "test.h"

TEST(CapacityZeroIsRefused) {
    bool thrown = false;
    try {
        SpscQueue<int> q(0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(CapacityOneManyTimes) {
    SpscQueue<int> q(1);
    for (int i = 0; i < 1000; ++i) {
        CHECK(q.try_push(int{i}));
        CHECK(!q.try_push(-1));
        CHECK_EQ(q.try_pop(), i);
        CHECK(!q.try_pop().has_value());
    }
}

TEST(PoppedElementsAreNotKeptAlive) {
    SpscQueue<std::shared_ptr<int>> q(4);
    const auto shared = std::make_shared<int>(1);
    CHECK(q.try_push(std::shared_ptr<int>(shared)));
    q.try_pop();
    CHECK_EQ(shared.use_count(), 1);
}

// Strings are not atomic at all. If the order of the memory accesses is wrong,
// TSan reports it here.
TEST(TwoThreadsWithStrings) {
    SpscQueue<std::string> q(5);
    constexpr int kCount = 50'000;
    std::thread producer([&] {
        for (int i = 0; i < kCount; ++i) {
            std::string s = "message number " + std::to_string(i);
            while (!q.try_push(std::move(s))) std::this_thread::yield();
        }
    });
    int wrong = 0;
    for (int i = 0; i < kCount; ++i) {
        std::optional<std::string> v;
        while (!(v = q.try_pop())) std::this_thread::yield();
        if (*v != "message number " + std::to_string(i)) ++wrong;
    }
    producer.join();
    CHECK_EQ(wrong, 0);
}
