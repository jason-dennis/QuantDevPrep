#include <algorithm>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "robot_route.h"
#include "test.h"

// Tries all ways of one length after the other, in the order of the alphabet.
TEST(CompareWithAllWays) {
    std::mt19937 random(12);
    for (int round = 0; round < 400; ++round) {
        std::vector<std::string> map(4, std::string(4, '.'));
        for (std::string& row : map)
            for (char& c : row)
                if (random() % 4 == 0) c = '#';
        const auto place = [&](char c) { map[random() % 4][random() % 4] = c; };
        place('1');
        place('a');
        place('E');
        const std::size_t sr = random() % 4;
        const std::size_t sc = random() % 4;
        map[sr][sc] = 'S';

        const auto lit = [&](int r, int c) {
            for (const auto& [dr, dc] : {std::pair{0, 1}, {0, -1}, {1, 0}, {-1, 0}})
                for (int y = r + dr, x = c + dc; y >= 0 && x >= 0 && y < 4 && x < 4; y += dr, x += dc) {
                    const char symbol = map[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
                    if (symbol == '#') break;
                    if (symbol == '1') return true;
                }
            return false;
        };
        if (lit(static_cast<int>(sr), static_cast<int>(sc))) continue;

        struct State {
            int r, c;
            bool off;
            std::string way;
        };
        std::vector<State> level{{static_cast<int>(sr), static_cast<int>(sc), false, ""}};
        std::set<std::string> found;
        for (int steps = 0; steps < 34 && found.empty(); ++steps) {
            // Of equal situations, only the first way in the alphabet is needed.
            std::vector<State> next;
            for (const State& s : level)
                for (const auto& [letter, dr, dc] : {std::tuple{'D', 1, 0}, {'L', 0, -1}, {'R', 0, 1}, {'U', -1, 0}}) {
                    State t{s.r + dr, s.c + dc, s.off, s.way + letter};
                    if (t.r < 0 || t.c < 0 || t.r > 3 || t.c > 3) continue;
                    const char symbol = map[static_cast<std::size_t>(t.r)][static_cast<std::size_t>(t.c)];
                    if (symbol == 'E') found.insert(t.way);
                    if (symbol == 'E' || symbol == '#' || symbol == '1' || (!t.off && lit(t.r, t.c))) continue;
                    t.off |= symbol == 'a';
                    next.push_back(t);
                }
            std::sort(next.begin(), next.end(), [](const State& a, const State& b) { return a.way < b.way; });
            level.clear();
            for (const State& s : next)
                if (std::none_of(level.begin(), level.end(),
                                 [&](const State& o) { return o.r == s.r && o.c == s.c && o.off == s.off; }))
                    level.push_back(s);
        }
        const std::optional<std::string> way = route(map);
        CHECK_EQ(way.has_value(), !found.empty());
        if (way) CHECK_EQ(*way, *found.begin());
        CHECK_EQ(shortest_route(map), way ? static_cast<int>(way->size()) : -1);
    }
}

TEST(WayThroughABigWarehouse) {
    std::vector<std::string> map(1'000, std::string(1'000, '.'));
    map[0][0] = 'S';
    map[999][999] = 'E';
    CHECK(route(map) == std::optional(std::string(999, 'D') + std::string(999, 'R')));
}
