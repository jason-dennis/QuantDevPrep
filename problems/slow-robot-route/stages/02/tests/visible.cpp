#include <optional>
#include <string>
#include <vector>

#include "robot_route.h"
#include "test.h"

using Way = std::optional<std::string>;

TEST(FirstInTheAlphabet) {
    CHECK(route({"S.", ".E"}) == Way("DR"));
    CHECK(route({"E.", ".S"}) == Way("LU"));
    CHECK(route({"S#E"}) == std::nullopt);
}

TEST(WayWithButton) {
    CHECK(route({"1.E", "#S#", "#a#"}) == Way("DUUR"));
    CHECK_EQ(shortest_route({"1.E", "#S#", "#a#"}), 4);
}
