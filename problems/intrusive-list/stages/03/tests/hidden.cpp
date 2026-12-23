#include <algorithm>
#include <iterator>
#include <memory>
#include <random>
#include <vector>

#include "intrusive_list.h"
#include "test.h"

namespace {
struct A {};
struct B {};
struct Item : Link<A>, Link<B> {
    int id = 0;
};
using ListA = IntrusiveList<Item, A>;
using ListB = IntrusiveList<Item, B>;
}  // namespace

TEST(DestroyedInAnyOrder) {
    std::mt19937 random(4);
    std::vector<std::unique_ptr<Item>> items;
    ListA a;
    ListB b;
    for (int i = 0; i < 200; ++i) {
        items.push_back(std::make_unique<Item>());
        items.back()->id = i;
        if (i % 2) a.push_back(*items.back());
        if (i % 3) b.push_front(*items.back());
    }
    std::ranges::shuffle(items, random);
    while (!items.empty()) {
        items.pop_back();
        std::ptrdiff_t in_a = 0, in_b = 0;
        for (const auto& item : items) {
            in_a += item->id % 2 != 0;
            in_b += item->id % 3 != 0;
        }
        CHECK_EQ(std::distance(a.begin(), a.end()), in_a);
        CHECK_EQ(std::distance(b.begin(), b.end()), in_b);
        CHECK(std::is_sorted(a.begin(), a.end(), [](const Item& x, const Item& y) { return x.id < y.id; }));
    }
}

TEST(TheListIsDestroyedFirst) {
    Item x, y;
    {
        ListA a;
        a.push_back(x);
        a.push_back(y);
    }
    CHECK(!x.Link<A>::is_linked() && !y.Link<A>::is_linked());
    ListA a;
    a.push_back(y);
    CHECK(a.front() == &y);
}

TEST(SortTheElements) {
    std::vector<Item> items(5);
    ListB list;
    for (std::size_t i = 0; i < 5; ++i) {
        items[i].id = 5 - static_cast<int>(i);
        list.push_back(items[i]);
    }
    std::ranges::sort(items, {}, &Item::id);
    // The values have moved, but the places in the list belong to the objects.
    std::vector<int> ids;
    for (const Item& item : list) ids.push_back(item.id);
    CHECK(ids == (std::vector<int>{1, 2, 3, 4, 5}));
}
