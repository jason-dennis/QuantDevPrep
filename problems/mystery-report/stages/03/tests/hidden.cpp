#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

#include "report.h"
#include "test.h"

TEST(SameAsTheReport) {
    std::mt19937 random(7);
    for (int round = 0; round < 50; ++round) {
        WaitTracker tracker;
        std::vector<int> prices;
        for (int i = 0; i < 60; ++i) {
            prices.push_back(static_cast<int>(random() % 15));
            for (const auto& f : tracker.add(prices.back())) {
                CHECK(prices[f.index] < prices.back());
                CHECK_EQ(f.index + static_cast<std::size_t>(f.steps) + 1, prices.size());
            }
            const std::vector<int> all = waits(prices);
            CHECK_EQ(tracker.longest(), report(prices));
            CHECK_EQ(tracker.longest(), *std::max_element(all.begin(), all.end()));
            CHECK_EQ(tracker.waiting(), static_cast<std::size_t>(std::count(all.begin(), all.end(), -1)));
        }
    }
}

TEST(EqualPricesKeepWaiting) {
    WaitTracker tracker;
    tracker.add(3);
    CHECK(tracker.add(3).empty());
    CHECK_EQ(tracker.waiting(), 2u);
    CHECK_EQ(tracker.add(4).size(), 2u);
}

TEST(OneMillionAdds) {
    WaitTracker tracker;
    for (int i = 0; i < 1'000'000; ++i) tracker.add(i % 1'000 == 999 ? 1'000 : 999 - i % 1'000);
    CHECK_EQ(tracker.longest(), 999);
    CHECK_EQ(tracker.waiting(), 1'000u);
}
