#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include "task_runner.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(DestructorRunsAllPriorities) {
    std::atomic<int> done{0};
    {
        TaskRunner r(2);
        for (int i = 0; i < 300; ++i)
            r.post([&] { done.fetch_add(1); }, static_cast<Priority>(i % 3));
    }
    CHECK_EQ(done.load(), 300);
}

TEST(FailedTasksReleaseWhatTheyOwn) {
    const auto shared = std::make_shared<int>(1);
    TaskRunner r(1);
    r.post([shared] { throw std::logic_error("broken"); });
    r.wait_idle();
    CHECK_EQ(shared.use_count(), 1);
    CHECK_EQ(r.failed(), 1u);
}

TEST(OrderInsideEveryPriority) {
    std::vector<int> order;
    std::atomic<bool> open{false};
    std::atomic<bool> blocked{false};
    TaskRunner r(1);
    r.post([&] {
        blocked.store(true);
        while (!open.load()) std::this_thread::sleep_for(1ms);
    });
    while (!blocked.load()) std::this_thread::sleep_for(1ms);
    for (int i = 0; i < 300; ++i)
        r.post([&order, i] { order.push_back(i); }, static_cast<Priority>(i % 3));
    open.store(true);
    r.wait_idle();
    CHECK_EQ(order.size(), 300u);
    std::size_t k = 0;
    for (int p = 0; p < 3; ++p)
        for (int i = p; i < 300; i += 3) CHECK_EQ(order[k++], i);
}
