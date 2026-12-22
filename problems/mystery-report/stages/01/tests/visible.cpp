#include <vector>

#include "report.h"
#include "test.h"

TEST(ShortLists) {
    CHECK_EQ(report({}), -1);
    CHECK_EQ(report({7}), -1);
    CHECK_EQ(report({1, 2}), 1);
    CHECK_EQ(report({2, 1}), -1);
    CHECK_EQ(report({1, 1, 2}), 2);
    CHECK_EQ(report({5, 1, 2, 9}), 3);
}

TEST(OneMillionPrices) {
    std::vector<int> prices;
    for (int i = 0; i < 1'000'000; ++i) prices.push_back(1'000'000 - i);
    CHECK_EQ(report(prices), -1);
    prices.back() = 2'000'000;
    CHECK_EQ(report(prices), 999'999);
}
