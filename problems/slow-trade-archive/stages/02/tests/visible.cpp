#include <cstdint>
#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

TEST(AddTrades) {
    TradeArchive archive({{"X", 10, 1, 5}, {"X", 30, 2, 7}});
    archive.add({"X", 40, 3, 1});
    archive.add({"X", 20, 4, 2});
    archive.add({"X", 30, 5, 3});
    archive.add({"Y", 1, 6, 9});
    CHECK(archive.find("X", 20, 30) == (std::vector<Trade>{{"X", 20, 4, 2}, {"X", 30, 2, 7}, {"X", 30, 5, 3}}));
    CHECK_EQ(archive.volume("X", 0, 100), 18);
    CHECK_EQ(archive.volume("X", 0, 20), 7);
    CHECK_EQ(archive.volume("Y", 1, 1), 9);
}

TEST(AddAndAsk) {
    TradeArchive archive({});
    for (int i = 0; i < 300'000; ++i) {
        archive.add({"X", i, 100, 1});
        CHECK_EQ(archive.volume("X", 0, i), i + 1);
    }
}
