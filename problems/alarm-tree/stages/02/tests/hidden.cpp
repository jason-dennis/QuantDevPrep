#include <vector>

#include "alarm_tree.h"
#include "test.h"

namespace {
std::vector<int> chain(int n) {
    std::vector<int> parents;
    for (int i = 0; i < n; ++i) parents.push_back(i - 1);
    return parents;
}
}  // namespace

TEST(LongChain) {
    AlarmTree tree(chain(200'000));
    tree.raise(199'999);
    CHECK_EQ(tree.shown().size(), 200'000u);
    // The whole way up is already open.
    for (int i = 0; i < 300'000; ++i) {
        const int node = 150'000 + i % 40'000;
        CHECK(tree.raise(node));
        CHECK(tree.clear(node));
    }
    tree.clear(199'999);
    CHECK(tree.shown().empty());
}

TEST(OpenAndCloseManySiblings) {
    std::vector<int> parents(200'000, 0);
    parents[0] = -1;
    AlarmTree tree(parents);
    for (int i = 1; i < 200'000; ++i) {
        CHECK(tree.raise(i));
        CHECK(tree.clear(i));
    }
    CHECK(tree.shown().empty());
    for (int i = 1; i < 200'000; ++i) tree.raise(i);
    for (int i = 1; i < 199'999; ++i) tree.clear(i);
    CHECK_EQ(tree.shown().size(), 200'000u);
    tree.clear(199'999);
    CHECK(tree.shown().empty());
}
