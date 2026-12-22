#include <string>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(NobodyIsSuitable) {
    TaxiRank rank({1, 2});
    CHECK(!rank.depart(0, Trip::Long).has_value());
    rank.arrive(0, "A", 100);
    rank.arrive(0, "B", 200);
    rank.arrive(0, "C", 300);
    CHECK(!rank.depart(0, Trip::Long).has_value());
    CHECK(rank.lanes(0) == (Lanes{{"A"}, {"B", "C"}}));
}

TEST(LongTripFromTheLastLane) {
    TaxiRank rank({2, 2, 2});
    rank.arrive(0, "a", 10);
    rank.arrive(0, "b", 20);
    rank.arrive(0, "c", 30);
    rank.arrive(0, "d", 40);
    rank.arrive(0, "e", 8'000);
    rank.arrive(0, "f", 7'000);
    CHECK_EQ(*rank.depart(0, Trip::Long), std::string("f"));
    // a went to the last lane, d moved to the front, and e moved to the middle.
    CHECK(rank.lanes(0) == (Lanes{{"b", "d"}, {"c", "e"}, {"a"}}));
    CHECK_EQ(*rank.depart(0, Trip::Long), std::string("e"));
    CHECK(rank.lanes(0) == (Lanes{{"c", "d"}, {"a", "b"}, {}}));
}

TEST(ShiftsEndBeforeALongTrip) {
    TaxiRank rank({1, 1});
    rank.arrive(0, "a", 10);
    rank.arrive(0, "b", 10'000);
    CHECK_EQ(*rank.depart(10, Trip::Long), std::string("b"));
    CHECK(!rank.depart(10).has_value());
}

TEST(ManyLongTrips) {
    TaxiRank rank({1, 200'000});
    // Only a few taxis are suitable, and they are hard to find.
    for (int i = 0; i < 100'000; ++i) rank.arrive(0, "s" + std::to_string(i), 100 + i % 3'000);
    for (int i = 0; i < 90'000; ++i) rank.arrive(0, "l" + std::to_string(i), 1'000'000 + i);
    for (int i = 0; i < 90'000; ++i) CHECK(rank.depart(1, Trip::Long).has_value());
    CHECK(!rank.depart(1, Trip::Long).has_value());
    CHECK(rank.depart(1).has_value());
}
