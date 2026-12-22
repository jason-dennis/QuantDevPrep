#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

TEST(SameTimeKeepsTheOrder) {
    TradeArchive archive({{"X", 5, 3, 1}, {"X", 5, 1, 1}, {"X", 4, 9, 1}, {"X", 5, 2, 1}});
    CHECK(archive.find("X", 5, 5) == (std::vector<Trade>{{"X", 5, 3, 1}, {"X", 5, 1, 1}, {"X", 5, 2, 1}}));
}

TEST(StrangeRanges) {
    TradeArchive archive({{"X", -5, 1, 1}, {"X", 5, 1, 2}});
    CHECK(archive.find("X", 5, -5).empty());
    CHECK_EQ(archive.volume("X", 5, -5), 0);
    CHECK_EQ(archive.volume("X", INT64_MIN, INT64_MAX), 3);
    CHECK_EQ(archive.volume("X", 6, INT64_MAX), 0);
    CHECK_EQ(TradeArchive({}).volume("X", 0, 1), 0);
}

TEST(CompareWithASimpleSearch) {
    std::mt19937 random(8);
    std::vector<Trade> trades;
    for (int i = 0; i < 300; ++i)
        trades.push_back({std::string(1, static_cast<char>('A' + random() % 3)),
                          static_cast<std::int64_t>(random() % 60), i, static_cast<std::int64_t>(random() % 50)});
    TradeArchive archive(trades);
    std::stable_sort(trades.begin(), trades.end(), [](const Trade& a, const Trade& b) { return a.time < b.time; });
    for (int i = 0; i < 300; ++i) {
        const std::string symbol(1, static_cast<char>('A' + random() % 4));
        const auto from = static_cast<std::int64_t>(random() % 70) - 5;
        const auto to = static_cast<std::int64_t>(random() % 70) - 5;
        std::vector<Trade> expected;
        std::int64_t volume = 0;
        for (const Trade& t : trades)
            if (t.symbol == symbol && t.time >= from && t.time <= to) {
                expected.push_back(t);
                volume += t.quantity;
            }
        CHECK(archive.find(symbol, from, to) == expected);
        CHECK_EQ(archive.volume(symbol, from, to), volume);
    }
}

TEST(OnlyOneSymbol) {
    std::vector<Trade> trades;
    for (int i = 0; i < 300'000; ++i) trades.push_back({"X", i, 100, 2});
    TradeArchive archive(trades);
    std::int64_t sum = 0;
    for (int i = 0; i < 300'000; ++i) sum += archive.volume("X", i / 2, 299'999);
    CHECK_EQ(sum, 135'000'300'000);
}
