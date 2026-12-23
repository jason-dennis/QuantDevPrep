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

TEST(ManyHands) {
    KitchenPass<int> pass(4);
    CHECK(pass.pop_for(0ns) == std::nullopt);
    for (int i = 1; i <= 4; ++i) pass.push(i);
    std::vector<Thread> cooks;
    cooks.emplace_back([&] { pass.push(5); });
    cooks.emplace_back([&] { pass.push(6); });
    std::this_thread::sleep_for(30ms);
    CHECK(pass.pop_many(3) == (std::vector<int>{1, 2, 3}));
    cooks.clear();  // both can continue
    CHECK_EQ(pass.size(), 3u);
    CHECK_EQ(pass.pop_many(100).size(), 3u);
}

TEST(Patience) {
    KitchenPass<int> pass(1);
    const auto start = std::chrono::steady_clock::now();
    CHECK(!pass.pop_for(30ms).has_value());
    CHECK(std::chrono::steady_clock::now() - start >= 30ms);
    Thread cook([&] {
        std::this_thread::sleep_for(20ms);
        pass.push(9);
    });
    CHECK(pass.pop_for(5s) == std::optional(9));
}
