#include <optional>
#include <string>
#include <vector>

#include "robot_route.h"
#include "test.h"

using Way = std::optional<std::string>;

TEST(TwoLasersOnOneCell) {
    CHECK(route({"#E#",
                 "1.2",
                 "#S#",
                 "a.b"}) == Way("DLRRLUUU"));
    CHECK(route({"#E#",
                 "1.2",
                 "#S#",
                 "a.."}) == std::nullopt);
}

TEST(LightGoesThroughOtherLasers) {
    CHECK(route({"12.E",
                 "##S#",
                 "##b#"}) == std::nullopt);
    CHECK(route({"12.E",
                 "##S#",
                 "#ab#"}) == Way("DLRUUR"));
}

TEST(EightLasers) {
    std::vector<std::string> map(100, std::string(100, '.'));
    for (std::size_t i = 0; i < 8; ++i) {
        const std::size_t row = 10 * (i + 1);
        map[row][0] = static_cast<char>('1' + i);
        map[row - 1][0] = map[row + 1][0] = '#';
        map[row - 5][i % 2 == 0 ? 99 : 1] = static_cast<char>('a' + i);
    }
    map[0][1] = 'S';
    map[99][99] = 'E';
    CHECK_EQ(shortest_route(map), 103 + 7 * 108 + 122);
    map[75][1] = '.';
    CHECK_EQ(shortest_route(map), -1);
}
