#include "alarm_tree.h"
#include "test.h"

TEST(BestLevelsOfTheExample) {
    AlarmTree tree({-1, 0, 0, 1, 1, 2});
    tree.raise(4);
    const Points points{10, 3, 1};
    CHECK(tree.best_levels(2, 1, points) == (LevelWindow{1, 14}));
    CHECK(tree.best_levels(2, 0, points) == (LevelWindow{0, 2}));
    CHECK(tree.best_levels(1, 5, points) == (LevelWindow{2, 13}));
    CHECK(tree.best_levels(9, 0, points) == (LevelWindow{0, 15}));
}

TEST(NoAlarms) {
    const AlarmTree tree({-1, 0, 1, 2});
    CHECK(tree.best_levels(2, 2, {10, 3, 1}) == (LevelWindow{1, 0}));
}
