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

TEST(NoDishIsLost) {
    for (int round = 0; round < 60; ++round) {
        KitchenPass<std::unique_ptr<int>> pass(2);
        std::atomic<long> pushed = 0, popped = 0;
        std::vector<Thread> threads;
        for (int c = 0; c < 3; ++c) {
            threads.emplace_back([&] {
                for (int i = 1;; ++i) {
                    if (!pass.push(std::make_unique<int>(i))) return;
                    pushed += i;
                }
            });
            threads.emplace_back([&] {
                while (const auto dish = pass.pop()) popped += **dish;
            });
        }
        std::this_thread::sleep_for(std::chrono::microseconds(200 * (round % 5)));
        pass.close();
        threads.clear();
        CHECK_EQ(pushed.load(), popped.load());
        CHECK_EQ(pass.size(), 0u);
    }
}

TEST(NoNewDishWhenThereIsRoom) {
    KitchenPass<int> pass(1);
    pass.push(1);
    std::atomic<bool> accepted = true;
    Thread cook([&] { accepted = pass.push(2); });
    std::this_thread::sleep_for(20ms);
    pass.close();
    pass.pop();
    cook.join();
    CHECK(!accepted);
    CHECK(!pass.pop().has_value());
}
