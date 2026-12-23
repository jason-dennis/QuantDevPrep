#include <atomic>
#include <chrono>
#include <ctime>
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

TEST(EveryDishArrivesOnce) {
    constexpr int kCooks = 4, kDishes = 4'000;
    for (const std::size_t capacity : {1u, 3u}) {
        KitchenPass<int> pass(capacity);
        std::vector<std::atomic<int>> seen(kCooks * kDishes);
        std::atomic<int> mistakes = 0;
        std::vector<Thread> threads;
        for (int c = 0; c < kCooks; ++c) {
            threads.emplace_back([&, c] {
                for (int i = 0; i < kDishes; ++i) pass.push(c * kDishes + i);
            });
            threads.emplace_back([&] {
                std::vector<int> last(kCooks, -1);
                for (int i = 0; i < kDishes; ++i) {
                    const int dish = pass.pop();
                    ++seen[static_cast<std::size_t>(dish)];
                    // The dishes of one cook stay in order.
                    int& l = last[static_cast<std::size_t>(dish / kDishes)];
                    if (dish <= l) ++mistakes;
                    l = dish;
                    if (pass.size() > capacity) ++mistakes;
                }
            });
        }
        threads.clear();
        for (const auto& s : seen) CHECK_EQ(s.load(), 1);
        CHECK_EQ(mistakes.load(), 0);
    }
}

TEST(WaitingThreadsSleep) {
    KitchenPass<int> empty(1), full(1);
    full.push(1);
    Thread waiter([&] { empty.pop(); });
    Thread cook([&] { full.push(2); });
    std::this_thread::sleep_for(20ms);
    const std::clock_t before = std::clock();
    std::this_thread::sleep_for(300ms);
    const double worked = static_cast<double>(std::clock() - before) / CLOCKS_PER_SEC;
    empty.push(1);
    full.pop();
    CHECK(worked < 0.15);
}
