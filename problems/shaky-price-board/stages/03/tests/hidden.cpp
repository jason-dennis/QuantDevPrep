#include <atomic>
#include <memory>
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

TEST(ListenersComeAndGo) {
    PriceBoard b;
    std::atomic<int> mistakes = 0;
    std::atomic<bool> done = false;
    std::vector<Thread> threads;
    for (int t = 0; t < 2; ++t)
        threads.emplace_back([&] {
            while (!done) b.set("A", 1);
        });
    for (int t = 0; t < 2; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 400; ++i) {
                const auto data = std::make_shared<std::vector<int>>(20, 7);
                const int id = b.subscribe([&, data](const std::string& s, int) {
                    if (s != "A" || data->back() != 7) ++mistakes;
                });
                if (!b.unsubscribe(id) || b.unsubscribe(id)) ++mistakes;
            }
        });
    threads[2].join();
    threads[3].join();
    done = true;
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
}

namespace {
struct Asks {
    PriceBoard* board = nullptr;
    int* seen = nullptr;
    ~Asks() {
        if (board) *seen = board->price("A");
    }
};
}  // namespace

TEST(TheDestructorOfAListenerMayAsk) {
    PriceBoard b;
    b.set("A", 42);
    int seen = 0;
    int id = -1;
    {
        const auto asks = std::make_shared<Asks>();
        asks->board = &b;
        asks->seen = &seen;
        id = b.subscribe([asks](const std::string&, int) {});
    }
    CHECK(b.unsubscribe(id));
    CHECK_EQ(seen, 42);
}
