#include <cstdint>
#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

TEST(SmallArchive) {
    TradeArchive archive({{"X", 30, 100, 5}, {"Y", 10, 50, 1}, {"X", 10, 101, 7}, {"X", 20, 102, 2}});
    CHECK(archive.find("X", 10, 20) == (std::vector<Trade>{{"X", 10, 101, 7}, {"X", 20, 102, 2}}));
    CHECK_EQ(archive.volume("X", 10, 30), 14);
    CHECK_EQ(archive.volume("X", 11, 19), 0);
    CHECK_EQ(archive.volume("Z", 0, 100), 0);
    CHECK(archive.find("Z", 0, 100).empty());
}

TEST(ManyQuestions) {
    std::vector<Trade> trades;
    for (int i = 0; i < 200'000; ++i) trades.push_back({"S" + std::to_string(i % 100), i, 100, 1});
    TradeArchive archive(trades);
    std::int64_t sum = 0;
    for (int i = 0; i < 200'000; ++i) sum += archive.volume("S" + std::to_string(i % 100), 0, i);
    CHECK(sum > 0);
    for (int i = 0; i < 100'000; ++i) CHECK_EQ(archive.find("S7", i, i + 99).size(), 1u);
}
