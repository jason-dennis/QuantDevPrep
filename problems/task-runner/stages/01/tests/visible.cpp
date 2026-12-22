#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "task_runner.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(RunsInOrderWithOneWorker) {
    std::vector<int> order;
    {
        TaskRunner r(1);
        for (int i = 0; i < 100; ++i) r.post([&order, i] { order.push_back(i); });
    }
    CHECK_EQ(order.size(), 100u);
    for (int i = 0; i < 100; ++i) CHECK_EQ(order[static_cast<std::size_t>(i)], i);
}

TEST(WaitIdleWaitsForRunningTasks) {
    std::atomic<int> done{0};
    TaskRunner r(2);
    for (int i = 0; i < 4; ++i) {
        r.post([&] {
            std::this_thread::sleep_for(20ms);
            done.fetch_add(1);
        });
    }
    r.wait_idle();
    CHECK_EQ(done.load(), 4);
    r.wait_idle();
}

TEST(TasksRunAtTheSameTime) {
    std::atomic<int> together{0};
    std::atomic<bool> all{true};
    TaskRunner r(3);
    for (int i = 0; i < 3; ++i) {
        r.post([&] {
            together.fetch_add(1);
            const auto end = std::chrono::steady_clock::now() + 5s;
            while (together.load() < 3) {
                if (std::chrono::steady_clock::now() > end) {
                    all.store(false);
                    return;
                }
                std::this_thread::sleep_for(1ms);
            }
        });
    }
    r.wait_idle();
    CHECK(all.load());
}
