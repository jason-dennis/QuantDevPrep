#include <atomic>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

#include "task_runner.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(ImportantTasksFirst) {
    std::string order;
    std::atomic<bool> open{false};
    std::atomic<bool> blocked{false};
    TaskRunner r(1);
    r.post([&] {
        blocked.store(true);
        while (!open.load()) std::this_thread::sleep_for(1ms);
    });
    while (!blocked.load()) std::this_thread::sleep_for(1ms);
    r.post([&] { order += "l1 "; }, Priority::Low);
    r.post([&] { order += "n1 "; });
    r.post([&] { order += "h1 "; }, Priority::High);
    r.post([&] { order += "n2 "; }, Priority::Normal);
    r.post([&] { order += "h2 "; }, Priority::High);
    open.store(true);
    r.wait_idle();
    CHECK_EQ(order, "h1 h2 n1 n2 l1 ");
}

TEST(WorkersSurviveExceptions) {
    std::atomic<int> done{0};
    TaskRunner r(2);
    for (int i = 0; i < 10; ++i) {
        r.post([] { throw std::runtime_error("broken"); });
        r.post([] { throw 42; });
        r.post([&] { done.fetch_add(1); });
    }
    r.wait_idle();
    CHECK_EQ(done.load(), 10);
    CHECK_EQ(r.failed(), 20u);
}
