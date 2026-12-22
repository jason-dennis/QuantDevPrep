#include <cstddef>
#include <random>
#include <vector>

#include "report.h"
#include "test.h"

TEST(CompareWaits) {
    std::mt19937 random(6);
    for (int round = 0; round < 300; ++round) {
        std::vector<int> prices(random() % 50);
        for (int& p : prices) p = static_cast<int>(random() % 12) - 6;
        std::vector<int> expected(prices.size(), -1);
        for (std::size_t i = 0; i < prices.size(); ++i)
            for (std::size_t j = i + 1; j < prices.size() && expected[i] == -1; ++j)
                if (prices[j] > prices[i]) expected[i] = static_cast<int>(j - i);
        CHECK_EQ(waits(prices), expected);
    }
}

TEST(WaitsOfALongList) {
    std::vector<int> prices;
    for (int i = 0; i < 500'000; ++i) prices.push_back(-i);
    prices.push_back(1);
    const std::vector<int> result = waits(prices);
    CHECK_EQ(result[0], 500'000);
    CHECK_EQ(result[499'999], 1);
    CHECK_EQ(result[500'000], -1);
}
