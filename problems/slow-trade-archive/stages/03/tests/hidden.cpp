#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

using Symbols = std::vector<std::string>;

TEST(NoVolume) {
    TradeArchive archive({{"A", 1, 1, 0}, {"B", 1, 1, 1}});
    CHECK_EQ(archive.busiest(0, 9, 5), (Symbols{"B"}));
    CHECK(archive.busiest(9, 0, 5).empty());
    CHECK(TradeArchive({}).busiest(0, 9, 5).empty());
}

TEST(ManyTradesAndFewSymbols) {
    std::vector<Trade> trades;
    for (int i = 0; i < 300'000; ++i) trades.push_back({std::string(1, static_cast<char>('A' + i % 10)), i, 1, 1 + i % 10});
    TradeArchive archive(trades);
    for (int i = 0; i < 20'000; ++i) CHECK_EQ(archive.busiest(i, 250'000 + i, 2), (Symbols{"J", "I"}));
}

TEST(ManyEqualSymbols) {
    std::vector<Trade> trades;
    for (int i = 999; i >= 100; --i) trades.push_back({"S" + std::to_string(i), 1, 1, 1});
    TradeArchive archive(trades);
    CHECK_EQ(archive.busiest(1, 1, 3), (Symbols{"S100", "S101", "S102"}));
    CHECK_EQ(archive.busiest(1, 1, 5'000).size(), 900u);
}
