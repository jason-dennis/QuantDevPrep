#include <string>
#include <vector>

#include "taxi_rank.h"
#include "test.h"

using Lanes = std::vector<std::vector<std::string>>;

TEST(ExampleFromTheDescription) {
    TaxiRank rank({1, 2, 2});
    CHECK(rank.arrive(0, "A", 100));
    CHECK(rank.arrive(0, "B", 300));
    CHECK(rank.arrive(0, "C", 200));
    CHECK(rank.arrive(0, "D", 400));
    CHECK(rank.lanes(0) == (Lanes{{"A"}, {"C", "B"}, {"D"}}));
    CHECK_EQ(*rank.depart(1), std::string("A"));
    CHECK(rank.lanes(1) == (Lanes{{"B"}, {"C", "D"}, {}}));
    CHECK_EQ(*rank.depart(2), std::string("B"));
    CHECK_EQ(*rank.depart(2), std::string("D"));
    CHECK_EQ(*rank.depart(2), std::string("C"));
    CHECK(!rank.depart(2).has_value());
}

TEST(ArrivalsThatAreRefused) {
    TaxiRank rank({1, 1});
    CHECK(!rank.arrive(10, "A", 10));
    CHECK(rank.arrive(10, "A", 11));
    CHECK(!rank.arrive(10, "A", 12));
    CHECK(rank.arrive(10, "B", 13));
    CHECK(!rank.arrive(10, "C", 13));
}
