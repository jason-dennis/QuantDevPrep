#include <vector>

#include "alarm_tree.h"
#include "test.h"

TEST(ManySiblings) {
    std::vector<int> parents(200'000, 1);
    parents[0] = -1;
    parents[1] = 0;
    AlarmTree tree(parents);
    // Always at least one alarm below node 1
    tree.raise(2);
    for (int i = 0; i < 200'000; ++i) {
        const int node = 3 + i % 199'000;
        CHECK(tree.raise(node));
        CHECK(tree.clear(node));
    }
    CHECK_EQ(tree.shown().size(), 200'000u);
}

TEST(SmallScreenOfABigTree) {
    // 100,000 rooms, and each of them has one machine
    std::vector<int> parents{-1};
    for (int i = 0; i < 100'000; ++i) parents.push_back(0);
    for (int i = 0; i < 100'000; ++i) parents.push_back(1 + i);
    AlarmTree tree(parents);
    for (int i = 0; i < 100'000; ++i) {
        tree.raise(100'001 + i);
        CHECK_EQ(tree.shown().size(), 3u);
        tree.clear(100'001 + i);
    }
}
