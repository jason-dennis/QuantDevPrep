#include <string>
#include <vector>

#include "test.h"
#include "trade_archive.h"

using Symbols = std::vector<std::string>;

TEST(TopSymbols) {
    TradeArchive archive({{"C", 1, 1, 5}, {"A", 2, 1, 3}, {"B", 3, 1, 5}, {"A", 9, 1, 100}});
    CHECK_EQ(archive.busiest(1, 3, 2), (Symbols{"B", "C"}));
    CHECK_EQ(archive.busiest(1, 9, 2), (Symbols{"A", "B"}));
    CHECK_EQ(archive.busiest(2, 3, 10), (Symbols{"B", "A"}));
    CHECK(archive.busiest(4, 8, 10).empty());
    CHECK(archive.busiest(1, 9, 0).empty());
}
