#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

TEST(CompareWhileAdding) {
    std::mt19937 random(3);
    std::vector<Trade> all;
    TradeArchive archive({});
    for (int i = 0; i < 500; ++i) {
        const Trade t{std::string(1, static_cast<char>('A' + random() % 2)),
                      i / 5 - static_cast<std::int64_t>(random() % 4 == 0 ? random() % 30 : 0), i,
                      static_cast<std::int64_t>(random() % 9)};
        archive.add(t);
        const auto at = std::upper_bound(all.begin(), all.end(), t, [](const Trade& a, const Trade& b) { return a.time < b.time; });
        all.insert(at, t);
        const std::int64_t from = static_cast<std::int64_t>(random() % 110) - 5;
        const std::int64_t to = from + static_cast<std::int64_t>(random() % 40);
        std::vector<Trade> expected;
        std::int64_t volume = 0;
        for (const Trade& x : all)
            if (x.symbol == "A" && x.time >= from && x.time <= to) {
                expected.push_back(x);
                volume += x.quantity;
            }
        CHECK(archive.find("A", from, to) == expected);
        CHECK_EQ(archive.volume("A", from, to), volume);
    }
}

TEST(AFewLateTrades) {
    TradeArchive archive({});
    for (int i = 0; i < 200'000; ++i) {
        archive.add({"X", i, 100, 1});
        if (i % 2'000 == 0) archive.add({"X", i / 2, 100, 1});
    }
    CHECK_EQ(archive.volume("X", 0, 200'000), 200'100);
}
