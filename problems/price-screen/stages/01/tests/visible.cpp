#include <atomic>
#include <thread>
#include <utility>
#include <vector>

#include "price_screen.h"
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

namespace {
struct Quote {
    long bid, bid_size, ask, ask_size;
};
}  // namespace

TEST(ExampleFromTheDescription) {
    LatestValue<Quote> screen({100, 5, 101, 7});
    CHECK_EQ(screen.load().ask, 101);
    CHECK_EQ(screen.load().bid_size, 5);
    screen.store({102, 1, 103, 1});
    CHECK_EQ(screen.load().bid, 102);
}

TEST(NeverAMixOfTwoValues) {
    LatestValue<Quote> screen({0, 0, 0, 0});
    std::atomic<bool> done = false;
    std::atomic<int> mistakes = 0;
    std::vector<Thread> readers;
    for (int r = 0; r < 3; ++r)
        readers.emplace_back([&] {
            long last = 0;
            while (!done) {
                const Quote q = screen.load();
                if (q.bid != q.bid_size || q.bid != q.ask || q.bid != q.ask_size || q.bid < last) ++mistakes;
                last = q.bid;
            }
        });
    for (long i = 1; i <= 200'000; ++i) {
        screen.store({i, i, i, i});
        if (i % 1'024 == 0) std::this_thread::yield();
    }
    done = true;
    readers.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(screen.load().bid, 200'000);
}
