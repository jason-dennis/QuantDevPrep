#include <atomic>
#include <chrono>
#include <optional>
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

TEST(ClosingExample) {
    KitchenPass<int> pass(5);
    CHECK(pass.push(1));
    CHECK(pass.push(2));
    pass.close();
    pass.close();
    CHECK(!pass.push(3));
    CHECK(pass.pop() == std::optional(1));
    CHECK(pass.pop() == std::optional(2));
    CHECK(pass.pop() == std::nullopt);
}

TEST(EverybodyWakesUp) {
    KitchenPass<int> empty(1), full(1);
    full.push(0);
    std::atomic<int> nothing = 0, refused = 0;
    std::vector<Thread> threads;
    for (int i = 0; i < 3; ++i) {
        threads.emplace_back([&] { nothing += !empty.pop().has_value(); });
        threads.emplace_back([&] { refused += !full.push(1); });
    }
    std::this_thread::sleep_for(30ms);
    empty.close();
    full.close();
    threads.clear();
    CHECK_EQ(nothing.load(), 3);
    CHECK_EQ(refused.load(), 3);
    CHECK_EQ(full.size(), 1u);
}
