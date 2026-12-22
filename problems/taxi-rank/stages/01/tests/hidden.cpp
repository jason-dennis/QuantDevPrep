#include <string>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(ShiftsThatEndTogether) {
    TaxiRank rank({2, 3});
    for (const char* plate : {"E", "D", "C", "A", "B"}) CHECK(rank.arrive(0, plate, 50));
    CHECK(rank.lanes(0) == (Lanes{{"D", "E"}, {"A", "B", "C"}}));
    CHECK_EQ(*rank.depart(0), std::string("D"));
    CHECK(rank.lanes(0) == (Lanes{{"C", "E"}, {"A", "B"}}));
}

TEST(ComeBackLater) {
    TaxiRank rank({1});
    CHECK(rank.arrive(0, "A", 50));
    rank.depart(1);
    CHECK(rank.arrive(2, "A", 40));
    CHECK_EQ(*rank.depart(3), std::string("A"));
}

TEST(VeryManyTaxis) {
    std::vector<std::size_t> places;
    for (int i = 0; i < 17; ++i) places.push_back(std::size_t{1} << i);
    TaxiRank rank(places);
    for (int i = 0; i < 131'071; ++i)
        CHECK(rank.arrive(0, std::to_string(i), 1'000'000 + i * 7'919LL % 100'003));
    CHECK(!rank.arrive(0, "x", 2'000'000));
    for (int i = 0; i < 100'000; ++i) {
        CHECK(rank.depart(1).has_value());
        CHECK(rank.arrive(1, "n" + std::to_string(i), 1'000'000 + i));
    }
}
