#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include "task_runner.h"
#include "test.h"

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

TEST(SoonerTaskWakesTheWorkers) {
    std::atomic<bool> done{false};
    TaskRunner r(2);
    r.post_after(1h, [] {});
    std::this_thread::sleep_for(20ms);  // the workers sleep until then
    r.post_after(20ms, [&] { done.store(true); });
    const auto end = Clock::now() + 5s;
    while (!done.load() && Clock::now() < end) std::this_thread::sleep_for(1ms);
    CHECK(done.load());
}

TEST(ThousandWaitingTasksNeedNoWorker) {
    std::atomic<int> done{0};
    std::atomic<bool> now{false};
    TaskRunner r(1);
    std::vector<TaskRunner::TaskId> ids;
    for (int i = 0; i < 1000; ++i) ids.push_back(r.post_after(100ms, [&] { done.fetch_add(1); }));
    r.post([&] { now.store(true); });
    r.wait_idle();
    CHECK(now.load());
    const auto end = Clock::now() + 8s;
    while (done.load() < 1000 && Clock::now() < end) std::this_thread::sleep_for(1ms);
    r.wait_idle();
    CHECK_EQ(done.load(), 1000);
    CHECK(!r.cancel(ids[0]));
}

TEST(EitherCancelledOrRunNeverBoth) {
    std::atomic<int> runs{0};
    int cancelled = 0;
    {
        TaskRunner r(2);
        std::vector<TaskRunner::TaskId> ids;
        for (int i = 0; i < 500; ++i)
            ids.push_back(r.post_after(std::chrono::milliseconds(i % 20), [&] { runs.fetch_add(1); }));
        for (const auto id : ids) {
            if (r.cancel(id)) ++cancelled;
            if (id % 50 == 0) std::this_thread::sleep_for(1ms);
        }
        r.wait_idle();
    }
    CHECK_EQ(runs.load() + cancelled, 500);
}

TEST(CancelledAndDroppedTasksReleaseWhatTheyOwn) {
    const auto shared = std::make_shared<int>(1);
    {
        TaskRunner r(1);
        const auto id = r.post_after(1h, [shared] {});
        r.post_after(1h, [shared] {});
        CHECK(r.cancel(id));
        CHECK_EQ(shared.use_count(), 2);
    }
    CHECK_EQ(shared.use_count(), 1);
}

TEST(TooLateToCancel) {
    std::atomic<bool> open{false};
    std::atomic<bool> ran{false};
    TaskRunner r(1);
    r.post([&] {
        while (!open.load()) std::this_thread::sleep_for(1ms);
    });
    const auto id = r.post_after(5ms, [&] { ran.store(true); });
    std::this_thread::sleep_for(30ms);  // the only worker is busy
    CHECK_EQ(r.cancel(id), false);
    open.store(true);
    r.wait_idle();
    CHECK(ran.load());
}

TEST(DelayedTasksCanFail) {
    std::atomic<bool> started{false};
    TaskRunner r(1);
    r.post_after(1ms, [&] {
        started.store(true);
        throw std::runtime_error("broken");
    });
    while (!started.load()) std::this_thread::sleep_for(1ms);
    r.wait_idle();
    CHECK_EQ(r.failed(), 1u);
}
