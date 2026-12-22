#include <algorithm>
#include <cstdint>
#include <random>
#include <vector>

#include "alarm_tree.h"
#include "test.h"

TEST(TheStrongestRoleCounts) {
    AlarmTree tree({-1, 0, 0, 1, 1});
    tree.raise(1);  // also an ancestor of 3
    tree.raise(3);
    CHECK(tree.best_levels(1, 1, {100, 10, 1}) == (LevelWindow{1, 110}));
    CHECK(tree.best_levels(1, 3, {100, 10, 1}) == (LevelWindow{2, 110}));
    tree.clear(1);
    tree.raise(2);  // now 1 is a sibling and an ancestor
    CHECK(tree.best_levels(1, 1, {100, 10, 1}) == (LevelWindow{1, 110}));
}

TEST(NegativePoints) {
    AlarmTree tree({-1, 0, 1, 2, 3});
    tree.raise(4);
    CHECK(tree.best_levels(2, 2, {-5, 0, -1}) == (LevelWindow{1, -2}));
    CHECK(tree.best_levels(3, 4, {-5, 0, -1}) == (LevelWindow{2, -7}));
}

TEST(CompareLevelsWithTheRules) {
    std::mt19937 random(9);
    for (int round = 0; round < 300; ++round) {
        const int n = 1 + static_cast<int>(random() % 20);
        std::vector<int> parents{-1};
        std::vector<int> level{0};
        for (int i = 1; i < n; ++i) {
            const int p = std::max(0, i - 1 - static_cast<int>(random() % 4));
            parents.push_back(p);
            level.push_back(level[static_cast<std::size_t>(p)] + 1);
        }
        const int levels = 1 + *std::max_element(level.begin(), level.end());
        AlarmTree tree(parents);
        std::vector<bool> alarm(static_cast<std::size_t>(n));
        for (int i = 0; i < 4; ++i) {
            const int node = static_cast<int>(random() % static_cast<unsigned>(n));
            tree.raise(node);
            alarm[static_cast<std::size_t>(node)] = true;
        }
        const Points points{static_cast<std::int64_t>(random() % 20), static_cast<std::int64_t>(random() % 20) - 5,
                            static_cast<std::int64_t>(random() % 20) - 5};
        std::vector<std::int64_t> sums(static_cast<std::size_t>(levels));
        for (const int id : tree.shown()) {
            const auto i = static_cast<std::size_t>(id);
            bool sibling = false;
            for (std::size_t k = 0; k < alarm.size(); ++k) sibling |= alarm[k] && parents[k] == parents[i];
            sums[static_cast<std::size_t>(level[i])] += alarm[i] ? points.alarm : sibling ? points.sibling : points.ancestor;
        }
        for (int count = 1; count <= levels + 1; ++count)
            for (int node = 0; node < n; ++node) {
                const int size = std::min(count, levels);
                LevelWindow best{-1, 0};
                for (int first = 0; first + size <= levels; ++first) {
                    const int l = level[static_cast<std::size_t>(node)];
                    if (l < first || l >= first + size) continue;
                    std::int64_t sum = 0;
                    for (int k = first; k < first + size; ++k) sum += sums[static_cast<std::size_t>(k)];
                    if (best.first_level == -1 || sum > best.points) best = {first, sum};
                }
                CHECK(tree.best_levels(count, node, points) == best);
            }
    }
}
