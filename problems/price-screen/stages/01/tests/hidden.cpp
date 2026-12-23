#include <array>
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

namespace {
struct Large {
    std::array<char, 203> data;  // not a multiple of 8
};
Large filled(char c) {
    Large l;
    l.data.fill(c);
    return l;
}
}  // namespace

TEST(LargeAndSmallValues) {
    LatestValue<char> small('a');
    small.store('b');
    CHECK_EQ(small.load(), 'b');

    LatestValue<Large> screen(filled('a'));
    std::atomic<bool> done = false;
    std::atomic<int> mistakes = 0;
    std::vector<Thread> readers;
    for (int r = 0; r < 2; ++r)
        readers.emplace_back([&] {
            while (!done) {
                const Large l = screen.load();
                for (const char c : l.data)
                    if (c != l.data[0]) {
                        ++mistakes;
                        break;
                    }
            }
        });
    for (int i = 0; i < 30'000; ++i) {
        screen.store(filled(static_cast<char>(i % 100)));
        if (i % 256 == 0) std::this_thread::yield();
    }
    done = true;
    readers.clear();
    CHECK_EQ(mistakes.load(), 0);
}

TEST(TheWriterIsVisible) {
    // The value says how much of this array has been written.
    std::vector<long> data(20'000, 0);
    LatestValue<long> size(0);
    std::atomic<int> mistakes = 0;
    Thread reader([&] {
        long seen = 0;
        while (seen < 20'000) {
            const long now = size.load();
            for (; seen < now; ++seen)
                if (data[static_cast<std::size_t>(seen)] != seen + 1) ++mistakes;
        }
    });
    for (long i = 0; i < 20'000; ++i) {
        data[static_cast<std::size_t>(i)] = i + 1;
        size.store(i + 1);
    }
    reader.join();
    CHECK_EQ(mistakes.load(), 0);
}
