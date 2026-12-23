#include <atomic>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "lazy_value.h"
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

TEST(EveryThreadSeesTheCompleteValue) {
    std::atomic<int> mistakes = 0;
    for (int round = 0; round < 500; ++round) {
        int calls = 0;  // not atomic, because create never runs twice at the same time
        auto create = [&] {
            ++calls;
            return std::vector<int>(50, round);
        };
        LazyValue<std::vector<int>, decltype(create)> value(create);
        std::vector<Thread> threads;
        for (int t = 0; t < 3; ++t)
            threads.emplace_back([&] {
                for (int i = 0; i < 5; ++i) {
                    const std::vector<int>& v = value.get();
                    if (v.size() != 50 || v.back() != round || !value.is_created()) ++mistakes;
                }
            });
        threads.clear();
        if (calls != 1) ++mistakes;
    }
    CHECK_EQ(mistakes.load(), 0);
}

TEST(OnlyOneThreadGetsTheException) {
    for (int round = 0; round < 200; ++round) {
        int calls = 0;
        auto create = [&] {
            if (++calls <= 2) throw std::runtime_error("not yet");
            return 7;
        };
        LazyValue<int, decltype(create)> value(create);
        std::atomic<int> exceptions = 0, values = 0;
        std::vector<Thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&] {
                try {
                    values += value.get() == 7;
                } catch (const std::runtime_error&) {
                    ++exceptions;
                }
            });
        threads.clear();
        CHECK_EQ(exceptions.load(), 2);
        CHECK_EQ(values.load(), 2);
        CHECK_EQ(calls, 3);
    }
}
