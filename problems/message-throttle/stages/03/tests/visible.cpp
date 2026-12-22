#include <atomic>
#include <thread>
#include <vector>

#include "test.h"
#include "throttle.h"

TEST(ReadyAt) {
    SessionThrottle t({3, 1000}, {1, 400});
    CHECK_EQ(t.ready_at(1, 50), 50);
    CHECK(t.allow(1, 100));
    CHECK_EQ(t.ready_at(1, 100), 500);
    CHECK_EQ(t.ready_at(2, 100), 100);
    CHECK(t.allow(2, 200));
    CHECK(t.allow(3, 300));
    CHECK_EQ(t.ready_at(1, 300), 1100);
    CHECK_EQ(t.ready_at(1, 5000), 5000);
    CHECK(!t.allow(1, 1099));
    CHECK(t.allow(1, 1100));
}

TEST(LimitHoldsForManyThreads) {
    SessionThrottle t({1000, 1'000'000}, {400, 1'000'000});
    std::atomic<int> allowed{0};
    std::vector<std::thread> threads;
    for (ClientId c = 0; c < 4; ++c) {
        threads.emplace_back([&, c] {
            for (Nanos i = 0; i < 5000; ++i)
                if (t.allow(c, i)) allowed.fetch_add(1);
        });
    }
    for (auto& th : threads) th.join();
    CHECK_EQ(allowed.load(), 1000);
}
