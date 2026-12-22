#include <random>
#include <set>
#include <vector>

#include "alarm_tree.h"
#include "test.h"

using Nodes = std::vector<int>;

TEST(OnlyTheRoot) {
    AlarmTree tree({-1});
    CHECK(tree.shown().empty());
    tree.raise(0);
    CHECK_EQ(tree.shown(), (Nodes{0}));
    tree.clear(0);
    CHECK(tree.shown().empty());
}

TEST(SharedAncestorsAndSiblings) {
    AlarmTree tree({-1, 0, 0, 1, 1, 2});
    tree.raise(3);
    tree.raise(4);
    tree.clear(3);
    CHECK_EQ(tree.shown(), (Nodes{0, 1, 3, 4}));
    tree.raise(5);
    CHECK_EQ(tree.shown(), (Nodes{0, 1, 3, 4, 2, 5}));
    tree.raise(0);
    tree.clear(4);
    tree.clear(5);
    CHECK_EQ(tree.shown(), (Nodes{0}));
}

TEST(CompareWithTheRules) {
    std::mt19937 random(1);
    for (int round = 0; round < 60; ++round) {
        const int n = 1 + static_cast<int>(random() % 25);
        std::vector<int> parents{-1};
        for (int i = 1; i < n; ++i) parents.push_back(static_cast<int>(random() % static_cast<unsigned>(i)));
        AlarmTree tree(parents);
        std::set<int> alarms;
        for (int step = 0; step < 60; ++step) {
            const int node = static_cast<int>(random() % static_cast<unsigned>(n));
            if (random() % 2)
                CHECK_EQ(tree.raise(node), alarms.insert(node).second);
            else
                CHECK_EQ(tree.clear(node), alarms.erase(node) == 1);

            std::set<int> expected;
            for (const int a : alarms) {
                for (int i = 0; i < n; ++i)
                    if (parents[static_cast<std::size_t>(i)] == parents[static_cast<std::size_t>(a)]) expected.insert(i);
                for (int up = a; up != -1; up = parents[static_cast<std::size_t>(up)]) expected.insert(up);
            }
            // The same nodes, and in the order of the screen
            const Nodes shown = tree.shown();
            CHECK_EQ(std::set<int>(shown.begin(), shown.end()), expected);
            CHECK_EQ(shown.size(), expected.size());
            Nodes order;
            Nodes open;
            if (expected.contains(0)) open.push_back(0);
            while (!open.empty()) {
                const int id = open.back();
                open.pop_back();
                order.push_back(id);
                for (int i = n - 1; i > 0; --i)
                    if (parents[static_cast<std::size_t>(i)] == id && expected.contains(i)) open.push_back(i);
            }
            CHECK_EQ(shown, order);
        }
    }
}
