#include <vector>

#include "alarm_tree.h"
#include "test.h"

using Nodes = std::vector<int>;

TEST(ExampleFromTheDescription) {
    AlarmTree tree({-1, 0, 0, 1, 1, 2});
    CHECK(tree.shown().empty());
    CHECK(tree.raise(4));
    CHECK_EQ(tree.shown(), (Nodes{0, 1, 3, 4}));
    CHECK(tree.raise(1));
    CHECK_EQ(tree.shown(), (Nodes{0, 1, 3, 4, 2}));
    CHECK(tree.clear(4));
    CHECK_EQ(tree.shown(), (Nodes{0, 1, 2}));
}

TEST(RaiseTwice) {
    AlarmTree tree({-1, 0, 0});
    CHECK(!tree.clear(1));
    CHECK(tree.raise(1));
    CHECK(!tree.raise(1));
    CHECK(tree.clear(1));
    CHECK(!tree.clear(1));
    CHECK(tree.shown().empty());
}
