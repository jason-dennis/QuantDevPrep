#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "lazy_value.h"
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

TEST(CreatedOnlyOnce) {
    std::atomic<int> calls = 0;
    auto create = [&] {
        ++calls;
        std::this_thread::sleep_for(30ms);
        return std::string("a table that is too long for the small buffer");
    };
    LazyValue<std::string, decltype(create)> table(create);
    std::atomic<int> right = 0;
    std::vector<Thread> threads;
    for (int i = 0; i < 8; ++i)
        threads.emplace_back([&] { right += table.get().size() == 45; });
    threads.clear();
    CHECK_EQ(calls.load(), 1);
    CHECK_EQ(right.load(), 8);
}

TEST(AskingDoesNotWait) {
    auto create = [] {
        std::this_thread::sleep_for(300ms);
        return 1;
    };
    LazyValue<int, decltype(create)> value(create);
    Thread creator([&] { value.get(); });
    std::this_thread::sleep_for(50ms);
    const auto start = std::chrono::steady_clock::now();
    CHECK(!value.is_created());
    CHECK(std::chrono::steady_clock::now() - start < 150ms);
    creator.join();
    CHECK(value.is_created());
}
