#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <utility>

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

TEST(ResetTheExample) {
    int calls = 0;
    auto create = [&] { return ++calls; };
    LazyValue<int, decltype(create)> table(create);
    table.reset();
    const std::shared_ptr<int> a = table.get();
    CHECK(a == table.get());
    table.reset();
    CHECK(!table.is_created());
    const std::shared_ptr<int> c = table.get();
    CHECK_EQ(*a, 1);
    CHECK_EQ(*c, 2);
    CHECK_EQ(calls, 2);
}

TEST(ResetWhileCreating) {
    std::atomic<int> calls = 0;
    auto create = [&] {
        const int number = ++calls;
        if (number == 1) std::this_thread::sleep_for(200ms);
        return number;
    };
    LazyValue<int, decltype(create)> table(create);
    std::shared_ptr<int> first;
    Thread creator([&] { first = table.get(); });
    std::this_thread::sleep_for(50ms);
    const auto start = std::chrono::steady_clock::now();
    table.reset();
    CHECK(std::chrono::steady_clock::now() - start < 100ms);
    CHECK_EQ(*table.get(), 2);
    creator.join();
    CHECK_EQ(*first, 1);
    CHECK_EQ(*table.get(), 2);
}
