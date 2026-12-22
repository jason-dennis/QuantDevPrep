#include <string>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(LongTripFromTheSecondLane) {
    TaxiRank rank({1, 2});
    rank.arrive(0, "A", 1'000);
    rank.arrive(0, "B", 9'000);
    rank.arrive(0, "C", 5'000);
    CHECK_EQ(*rank.depart(0, Trip::Long), std::string("C"));
    CHECK(rank.lanes(0) == (Lanes{{"B"}, {"A"}}));
}

TEST(TakeTheOneThatIsJustGoodEnough) {
    TaxiRank rank({3});
    rank.arrive(0, "A", 3'599);
    rank.arrive(0, "B", 9'000);
    rank.arrive(0, "C", 3'600);
    CHECK_EQ(*rank.depart(0, Trip::Long), std::string("C"));
    CHECK_EQ(*rank.depart(0), std::string("A"));
    CHECK(!rank.depart(5'401, Trip::Long).has_value());
    CHECK_EQ(*rank.depart(5'401, Trip::Short), std::string("B"));
}
