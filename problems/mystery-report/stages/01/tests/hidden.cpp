#include <algorithm>
#include <climits>
#include <cstddef>
#include <vector>

#include "report.h"
#include "test.h"

TEST(AllListsWithUpToSevenPrices) {
    for (std::size_t n = 1; n <= 7; ++n) {
        std::vector<int> prices(n, 0);
        while (true) {
            int expected = -1;
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t j = i + 1; j < n; ++j)
                    if (prices[j] > prices[i]) {
                        expected = std::max(expected, static_cast<int>(j - i));
                        break;
                    }
            CHECK_EQ(report(prices), expected);
            std::size_t k = 0;
            while (k < n && ++prices[k] == 4) prices[k++] = 0;
            if (k == n) break;
        }
    }
}

TEST(ExtremePrices) {
    CHECK_EQ(report({INT_MAX, INT_MIN, INT_MAX}), 1);
    CHECK_EQ(report({INT_MIN, INT_MIN, INT_MIN + 1}), 2);
    CHECK_EQ(report({INT_MAX, INT_MAX}), -1);
}

TEST(ManyEqualPrices) {
    std::vector<int> prices(1'000'000, 5);
    CHECK_EQ(report(prices), -1);
    prices.push_back(6);
    CHECK_EQ(report(prices), 1'000'000);
}
