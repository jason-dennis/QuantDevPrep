#include <atomic>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "bus.h"
#include "test.h"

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

TEST(ManySenders) {
    Bus bus;
    std::atomic<int> calls{0};
    for (int i = 0; i < 3; ++i) bus.subscribe("t", [&](const std::string&) { ++calls; });
    std::vector<Thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 500; ++i) bus.publish("t", "m");
        });
    for (auto& t : threads) t.join();
    CHECK_EQ(calls.load(), 6'000);
}
