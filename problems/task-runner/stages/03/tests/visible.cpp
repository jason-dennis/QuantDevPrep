#include <atomic>
#include <chrono>
#include <string>
#include <thread>

#include "task_runner.h"
#include "test.h"

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

TEST(RunsLaterAndInOrder) {
    std::string order;
    std::atomic<int> done{0};
    TaskRunner r(1);
    const auto start = Clock::now();
    Clock::time_point first;
    r.post_after(120ms, [&] { order += "c"; done.fetch_add(1); });
    r.post_after(60ms, [&] { first = Clock::now(); order += "b"; done.fetch_add(1); });
    r.post([&] { order += "a"; done.fetch_add(1); });
    while (done.load() < 3) std::this_thread::sleep_for(1ms);
    r.wait_idle();
    CHECK_EQ(order, "abc");
    CHECK(first - start >= 60ms);
}

TEST(Cancel) {
    std::atomic<int> runs{0};
    TaskRunner r(1);
    const auto id = r.post_after(50ms, [&] { runs.fetch_add(1); });
    CHECK(r.cancel(id));
    CHECK(!r.cancel(id));
    CHECK(!r.cancel(id + 1000));
    std::this_thread::sleep_for(100ms);
    CHECK_EQ(runs.load(), 0);
}

TEST(NobodyWaitsForTheFuture) {
    std::atomic<int> runs{0};
    const auto start = Clock::now();
    {
        TaskRunner r(2);
        r.post_after(1h, [&] { runs.fetch_add(1); });
        r.wait_idle();
    }
    CHECK(Clock::now() - start < 5s);
    CHECK_EQ(runs.load(), 0);
}
