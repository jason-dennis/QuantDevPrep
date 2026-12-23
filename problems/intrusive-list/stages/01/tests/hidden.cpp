#include <deque>
#include <random>
#include <string>
#include <vector>

#include "intrusive_list.h"
#include "test.h"

namespace {
struct Item : Link {
    int id = 0;
};
// Takes everything out of the list to read its order.
std::string drain(IntrusiveList<Item>& list) {
    std::string result;
    while (Item* item = list.front()) {
        result += static_cast<char>('a' + item->id);
        IntrusiveList<Item>::remove(*item);
    }
    return result;
}
}  // namespace

TEST(AlreadyInAList) {
    Item items[3];
    for (int i = 0; i < 3; ++i) items[i].id = i;
    IntrusiveList<Item> first, second;
    first.push_back(items[0]);
    first.push_back(items[0]);
    first.push_front(items[0]);
    first.push_back(items[1]);
    second.push_back(items[2]);
    second.push_front(items[0]);
    CHECK_EQ(first.front()->id, 1);
    CHECK_EQ(drain(first), std::string("b"));
    CHECK_EQ(drain(second), std::string("ac"));
    IntrusiveList<Item>::remove(items[0]);
}

TEST(TheDestructorRemovesAll) {
    Item a, b;
    {
        IntrusiveList<Item> list;
        list.push_back(a);
        list.push_back(b);
    }
    CHECK(!a.is_linked() && !b.is_linked());
    IntrusiveList<Item> list;
    list.push_back(a);
    CHECK(list.front() == &a && list.back() == &a);
}

TEST(CompareWithAVector) {
    std::mt19937 random(3);
    std::deque<Item> items(20);
    for (int i = 0; i < 20; ++i) items[static_cast<std::size_t>(i)].id = i;
    for (int round = 0; round < 200; ++round) {
        IntrusiveList<Item> list;
        std::vector<int> expected;
        for (int step = 0; step < 60; ++step) {
            const int id = static_cast<int>(random() % 20);
            Item& item = items[static_cast<std::size_t>(id)];
            CHECK_EQ(item.is_linked(), std::erase(expected, id) == 1);
            const auto action = random() % 3;
            if (action == 0) {
                IntrusiveList<Item>::remove(item);
            } else if (action == 1) {
                list.push_front(item);
                expected.insert(expected.begin(), id);
            } else {
                list.push_back(item);
                expected.push_back(id);
            }
            CHECK_EQ(list.empty(), expected.empty());
            if (!expected.empty()) CHECK(list.front()->id == expected.front() && list.back()->id == expected.back());
        }
        std::string text;
        for (const int id : expected) text += static_cast<char>('a' + id);
        CHECK_EQ(drain(list), text);
    }
}
