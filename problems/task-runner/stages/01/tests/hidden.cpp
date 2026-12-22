#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include "task_runner.h"
#include "test.h"

TEST(NoWorkers) {
    bool thrown = false;
    try {
        TaskRunner r(0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(TasksCanPostTasks) {
    std::atomic<int> count{0};
    {
        TaskRunner r(3);
        std::function<void(int)> split = [&](int depth) {
            count.fetch_add(1);
            if (depth == 0) return;
            r.post([&split, depth] { split(depth - 1); });
            r.post([&split, depth] { split(depth - 1); });
        };
        r.post([&split] { split(9); });
        r.wait_idle();
        r.post([&count] { count.fetch_add(1000); });
    }
    CHECK_EQ(count.load(), 1023 + 1000);
}

TEST(ChainOfTasksIsFinishedByTheDestructor) {
    struct Chain {
        TaskRunner* runner = nullptr;
        std::atomic<int> count{0};
        void next() {
            if (count.fetch_add(1) + 1 < 500) runner->post([this] { next(); });
        }
    } chain;
    {
        TaskRunner r(2);
        chain.runner = &r;
        r.post([&chain] { chain.next(); });
    }
    CHECK_EQ(chain.count.load(), 500);
}

TEST(RunningTaskIsNotIdle) {
    std::atomic<bool> started{false};
    std::atomic<bool> finished{false};
    TaskRunner r(1);
    r.post([&] {
        started.store(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        finished.store(true);
    });
    while (!started.load()) std::this_thread::yield();  // now the queue is empty
    r.wait_idle();
    CHECK(finished.load());
}

TEST(ManyThreadsPost) {
    std::atomic<int> count{0};
    TaskRunner r(4);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&] {
            for (int i = 0; i < 5000; ++i) r.post([&] { count.fetch_add(1, std::memory_order_relaxed); });
        });
    }
    for (auto& t : threads) t.join();
    r.wait_idle();
    CHECK_EQ(count.load(), 20'000);
}

TEST(FinishedTasksReleaseWhatTheyOwn) {
    const auto shared = std::make_shared<int>(1);
    TaskRunner r(1);
    r.post([shared] {});
    r.wait_idle();
    CHECK_EQ(shared.use_count(), 1);
}
