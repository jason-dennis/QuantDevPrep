#include <atomic>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "price_board.h"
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

TEST(AListenerWaitsForAnotherThread) {
    PriceBoard b;
    b.subscribe([&](const std::string& s, int p) {
        if (s != "A") return;
        Thread other([&] { b.set("B", b.price("A") + p); });
    });
    b.set("A", 5);
    CHECK_EQ(b.price("B"), 10);
}

TEST(ManyThreads) {
    PriceBoard b;
    std::atomic<int> calls = 0;
    b.subscribe([&](const std::string&, int) { ++calls; });
    std::vector<Thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 500; ++i) {
                b.set(std::to_string(i % 20), 1 + t);
                b.price("3");
                b.average();
                b.most_expensive();
                b.newest(2);
                if (i % 50 == 0) b.remove("7");
            }
        });
    threads.clear();
    CHECK_EQ(calls.load(), 2'000);
    CHECK(b.size() >= 19 && b.size() <= 20);
}
