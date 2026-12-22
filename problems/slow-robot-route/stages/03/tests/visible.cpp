#include <optional>
#include <string>
#include <vector>

#include "robot_route.h"
#include "test.h"

using Way = std::optional<std::string>;

TEST(TwoLasers) {
    CHECK(route({"b.S.a",
                 "##.##",
                 "1...#",
                 "##.##",
                 "2...#",
                 "##E##"}) == Way("LLRRRRLLDDDDD"));
    CHECK(route({"..S.a",
                 "##.##",
                 "1...#",
                 "##.##",
                 "2...#",
                 "##E##"}) == std::nullopt);
}
