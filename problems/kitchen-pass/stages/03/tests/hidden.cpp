#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "kitchen_pass.h"
#include "test.h"

using namespace std::chrono_literals;

namespace {
// Joins in its destructor, like std::jthread, which is not in every standard library yet.
class Thread {
public:
    template <class Function>
    explicit Thread(Function function) : thread_(std::move(function)) {}
    Thread(Thread&&) noexcept = default;
    ~Thread() {
        if (thread_.joinable()) thread_.join();
    }
    void join() { thread_.join(); }

private:
    std::thread thread_;
};
}  // namespace

TEST(ClosedAndEmpty) {
    KitchenPass<std::unique_ptr<int>> pass(3);
    CHECK(pass.pop_many(0).empty());
    pass.push(std::make_unique<int>(1));
    pass.close();
    CHECK(pass.pop_many(0).empty());
    CHECK_EQ(pass.pop_many(5).size(), 1u);
    CHECK(pass.pop_many(5).empty());
    const auto start = std::chrono::steady_clock::now();
    CHECK(!pass.pop_for(5s).has_value());
    CHECK(std::chrono::steady_clock::now() - start < 2s);
}

TEST(AllCooksContinue) {
    for (int round = 0; round < 20; ++round) {
        KitchenPass<int> pass(3);
        for (int i = 0; i < 3; ++i) pass.push(i);
        std::atomic<int> finished = 0;
        std::vector<Thread> cooks;
        for (int i = 0; i < 3; ++i)
            cooks.emplace_back([&] {
                pass.push(7);
                ++finished;
            });
        std::this_thread::sleep_for(5ms);
        CHECK_EQ(pass.pop_many(3).size(), 3u);
        cooks.clear();
        CHECK_EQ(finished.load(), 3);
    }
}

TEST(AllWaysToTakeADish) {
    KitchenPass<int> pass(5);
    std::atomic<long> pushed = 0, popped = 0;
    std::atomic<int> mistakes = 0;
    std::vector<Thread> waiters;
    waiters.emplace_back([&] {
        while (const auto dish = pass.pop()) popped += *dish;
    });
    waiters.emplace_back([&] {
        while (true) {
            const std::vector<int> dishes = pass.pop_many(3);
            if (dishes.empty()) return;
            if (dishes.size() > 3) ++mistakes;
            for (std::size_t i = 0; i < dishes.size(); ++i) {
                popped += dishes[i];
                if (i > 0 && dishes[i] != dishes[i - 1] + 1) ++mistakes;
            }
        }
    });
    std::atomic<bool> closed = false;
    waiters.emplace_back([&] {
        while (true) {
            const bool was_closed = closed;
            if (const auto dish = pass.pop_for(50us)) popped += *dish;
            else if (was_closed) return;
        }
    });
    for (int i = 1; i <= 20'000; ++i) {
        CHECK(pass.push(i));
        pushed += i;
    }
    pass.close();
    closed = true;
    waiters.clear();
    CHECK_EQ(pushed.load(), popped.load());
    CHECK_EQ(mistakes.load(), 0);
}
