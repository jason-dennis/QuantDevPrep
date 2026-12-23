#include <atomic>
#include <cstdint>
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

TEST(VersionAndValueBelongTogether) {
    struct Pair {
        std::uint64_t a, b, c;
    };
    constexpr std::uint64_t kLast = 200'000;
    LatestValue<Pair> screen({1, 1, 1});
    std::atomic<int> mistakes = 0;
    std::vector<Thread> readers;
    for (int r = 0; r < 3; ++r)
        readers.emplace_back([&] {
            std::uint64_t version = 0;
            Pair p{};
            while (version < kLast) {
                const std::uint64_t before = version;
                if (screen.load_if_new(version, p)) {
                    if (version <= before || p.a != version || p.b != version || p.c != version) ++mistakes;
                } else {
                    if (version != before) ++mistakes;
                    std::this_thread::yield();
                }
            }
        });
    for (std::uint64_t i = 2; i <= kLast; ++i) {
        screen.store({i, i, i});
        if (i % 1'024 == 0) std::this_thread::yield();
    }
    readers.clear();
    CHECK_EQ(mistakes.load(), 0);
}
