#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "conflator.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(CloseWakesASleepingConsumer) {
    Conflator c;
    std::thread closer([&] {
        std::this_thread::sleep_for(20ms);
        c.close();
    });
    const auto start = std::chrono::steady_clock::now();
    const bool got = c.wait(8s).has_value();
    closer.join();
    CHECK(!got);
    CHECK(std::chrono::steady_clock::now() - start < 4s);
}

TEST(NoVolumeIsLostBetweenThreads) {
    Conflator c;
    constexpr int kFeeds = 3;
    constexpr int kTrades = 20'000;
    std::vector<std::thread> feeds;
    for (int f = 0; f < kFeeds; ++f) {
        feeds.emplace_back([&c] {
            for (int i = 0; i < kTrades; ++i) {
                c.publish_trade(static_cast<SymbolId>(i % 11), i, 1);
                c.publish(static_cast<SymbolId>(i % 11), {i, i + 1});
            }
        });
    }
    std::int64_t volume = 0;
    bool torn = false;
    std::thread strategy([&] {
        while (const auto u = c.wait(5s)) {
            if (u->trades) volume += u->trades->volume;
            if (u->quote && u->quote->ask != u->quote->bid + 1) torn = true;
        }
    });
    for (auto& f : feeds) f.join();
    c.close();
    strategy.join();
    CHECK_EQ(volume, kFeeds * kTrades);
    CHECK(!torn);
}
