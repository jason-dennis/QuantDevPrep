#include <string>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(TwoTaxisAreGone) {
    TaxiRank rank({1, 2, 2});
    rank.arrive(0, "A", 100);
    rank.arrive(0, "B", 300);
    rank.arrive(0, "C", 200);
    rank.arrive(0, "D", 400);
    CHECK(rank.lanes(250) == (Lanes{{"B"}, {"D"}, {}}));
    CHECK(rank.arrive(250, "A", 1000));
    // B is gone, and A moves up, because its shift ends later than that of D.
    CHECK(rank.lanes(399) == (Lanes{{"A"}, {"D"}, {}}));
    CHECK(rank.lanes(400) == (Lanes{{"A"}, {}, {}}));
    CHECK(!rank.depart(1000).has_value());
}
