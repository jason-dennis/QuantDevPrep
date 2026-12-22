#include <string>
#include <vector>

#include "robot_route.h"
#include "test.h"

TEST(NoStartOrNoExit) {
    CHECK_EQ(shortest_route({".E"}), -1);
    CHECK_EQ(shortest_route({"S."}), -1);
}

TEST(GoBackAfterTheButton) {
    // Into the side street, press the button, and the same way back
    CHECK_EQ(shortest_route({"1.E",
                             "#S#",
                             "#a#"}), 4);
}

TEST(ShelvesStopTheLight) {
    CHECK_EQ(shortest_route({"1#S.E"}), 2);
    CHECK_EQ(shortest_route({"S.#1",
                             "..E#"}), 3);
}

TEST(ButtonInTheLight) {
    CHECK_EQ(shortest_route({"S#1#",
                             ".#a#",
                             "...E"}), -1);
}

TEST(TheLaserIsAnObstacle) {
    CHECK_EQ(shortest_route({"Sa.",
                             "..1",
                             "##E"}), -1);
}

TEST(LongWayThroughABigWarehouse) {
    // A snake with the button at one end and the exit at the other
    const std::size_t n = 501;
    std::vector<std::string> map(n, std::string(n, '.'));
    for (std::size_t r = 1; r < n; r += 2) {
        map[r] = std::string(n, '#');
        map[r][r % 4 == 1 ? n - 1 : 0] = '.';
    }
    map[n - 1][0] = 'S';
    map[0][0] = 'E';
    CHECK_EQ(shortest_route(map), 250 * 500 + 500);
}

TEST(ButtonFarAway) {
    std::vector<std::string> map(800, std::string(800, '.'));
    map[400] = std::string(800, '#');
    map[400][10] = '.';  // the only door
    map[401][500] = '1';  // lights up everything behind the door
    map[799][799] = 'E';
    map[0][0] = 'S';
    CHECK_EQ(shortest_route(map), -1);
    map[0][799] = 'a';
    CHECK_EQ(shortest_route(map), 799 + (789 + 400) + (399 + 789));
}
