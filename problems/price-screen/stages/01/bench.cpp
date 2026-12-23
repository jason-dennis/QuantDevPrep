#include <atomic>
#include <thread>
#include <utility>

#include "bench.h"
#include "price_screen.h"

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

BENCH("5,000,000 times store while another thread reads") {
    struct Quote {
        long bid, bid_size, ask, ask_size;
    };
    LatestValue<Quote> screen({0, 0, 0, 0});
    std::atomic<bool> done = false;
    Thread reader([&] {
        while (!done) qdp::keep(screen.load());
    });
    bench.run(5'000'000, 256, [&](std::size_t i) {
        const long n = static_cast<long>(i);
        screen.store({n, n, n, n});
    });
    done = true;
}
