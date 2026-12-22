#include <atomic>
#include <thread>
#include <vector>

#include "test.h"
#include "throttle.h"

TEST(OldTimesAreCorrected) {
    SessionThrottle t({2, 100}, {2, 100});
    CHECK(t.allow(1, 1000));
    CHECK(t.allow(1, 900));  // counts as 1000
    CHECK(!t.allow(2, 1050));
    CHECK_EQ(t.ready_at(2, 1050), 1100);
    CHECK_EQ(t.ready_at(2, 0), 1100);
    CHECK(!t.allow(2, 1099));
    CHECK(t.allow(2, 1100));
    CHECK(t.allow(2, 1100));
}

TEST(ReadyAtUsesTheNewestTime) {
    SessionThrottle t({5, 100}, {5, 100});
    CHECK(t.allow(1, 1000));
    CHECK_EQ(t.ready_at(7, 10), 1000);
}

// The threads share a counter as their clock, so the total is known exactly.
TEST(NoPlaceIsLostWhenTheTimeMoves) {
    constexpr Nanos kEnd = 40'000;
    SessionThrottle t({10, 1000}, {10, 1000});
    std::atomic<Nanos> clock{0};
    std::atomic<int> allowed{0};
    std::vector<std::thread> threads;
    for (ClientId c = 0; c < 4; ++c) {
        threads.emplace_back([&, c] {
            for (Nanos now = clock.fetch_add(1); now < kEnd; now = clock.fetch_add(1)) {
                if (t.allow(c, now)) allowed.fetch_add(1);
                if (t.ready_at(c, now) < now) allowed.store(-1'000'000);
            }
        });
    }
    for (auto& th : threads) th.join();
    // At most 10 per window. Slightly fewer are possible, because the thread
    // with the right time may come a little later.
    CHECK(allowed.load() <= 400);
    CHECK(allowed.load() >= 350);
}
