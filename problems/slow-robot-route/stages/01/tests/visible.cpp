#include <string>
#include <vector>

#include "robot_route.h"
#include "test.h"

TEST(WithoutLaser) {
    CHECK_EQ(shortest_route({"S.E"}), 2);
    CHECK_EQ(shortest_route({"S#E"}), -1);
    CHECK_EQ(shortest_route({"S#E", "..."}), 4);
}

TEST(PressTheButton) {
    // The way through the middle is in the light.
    CHECK_EQ(shortest_route({"S#1#",
                             "a..E"}), 4);
    CHECK_EQ(shortest_route({"S#1#",
                             "...E"}), -1);
    // The exit itself may be in the light.
    CHECK_EQ(shortest_route({"S#1",
                             "..E"}), 3);
}

TEST(EmptyWarehouse) {
    std::vector<std::string> map(1'000, std::string(1'000, '.'));
    map[0][0] = 'S';
    map[999][999] = 'E';
    CHECK_EQ(shortest_route(map), 1'998);
}
