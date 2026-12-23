#include <algorithm>
#include <iterator>
#include <random>
#include <vector>

#include "intrusive_list.h"
#include "test.h"

namespace {
struct Item : Link {
    int id = 0;
};
using List = IntrusiveList<Item>;
}  // namespace

TEST(RemoveWhileIterating) {
    std::vector<Item> items(100);
    List list;
    for (int i = 0; i < 100; ++i) {
        items[static_cast<std::size_t>(i)].id = i;
        list.push_back(items[static_cast<std::size_t>(i)]);
    }
    const auto kept = List::iterator_to(items[51]);
    for (auto it = list.begin(); it != list.end();) it = it->id % 3 ? list.erase(it) : std::next(it);
    CHECK_EQ(std::distance(list.begin(), list.end()), 34);
    CHECK(kept->id == 51 && std::next(kept)->id == 54);
    std::vector<int> backwards;
    for (auto it = list.end(); it != list.begin();) backwards.push_back((--it)->id);
    CHECK_EQ(backwards.front(), 99);
    CHECK(std::ranges::is_sorted(backwards, std::greater<>()));
}

TEST(InsertAtItself) {
    Item a, b;
    a.id = 1;
    b.id = 2;
    List list;
    list.insert(list.end(), a);
    list.insert(list.begin(), a);
    CHECK_EQ(std::distance(list.begin(), list.end()), 1);
    list.insert(List::iterator_to(a), b);
    CHECK_EQ(list.front()->id, 2);
    list.insert(list.end(), a);
    list.insert(list.end(), b);
    CHECK(list.front() == &a && list.back() == &b);
}

TEST(SmallThings) {
    const List empty;
    CHECK(empty.begin() == empty.end());
    List::iterator nowhere;
    nowhere = List::iterator();
    CHECK(nowhere == List::iterator());
    Item a;
    List list;
    list.push_back(a);
    auto it = list.begin();
    CHECK(&*it++ == &a && it == list.end());
    CHECK(it-- == list.end() && it == list.begin());
    const List::const_iterator fixed = it;
    CHECK(fixed == list.begin());
}
