#include <algorithm>
#include <iterator>
#include <type_traits>
#include <vector>

#include "intrusive_list.h"
#include "test.h"

namespace {
struct Order : Link {
    explicit Order(int i) : id(i) {}
    int id;
};
using List = IntrusiveList<Order>;
std::vector<int> ids(const List& list) {
    std::vector<int> result;
    for (const Order& o : list) result.push_back(o.id);
    return result;
}
}  // namespace

TEST(IterateTheExample) {
    Order a(1), b(2), c(3);
    List list;
    list.push_back(a);
    list.push_back(b);
    list.push_back(c);
    for (Order& o : list) o.id *= 10;
    auto it = std::ranges::find(list, 20, &Order::id);
    CHECK(&*it == &b);
    it = list.erase(it);
    CHECK_EQ(it->id, 30);
    it = list.insert(it, a);
    CHECK_EQ(it->id, 10);
    CHECK(ids(list) == (std::vector<int>{10, 30}));
    CHECK_EQ(std::distance(list.begin(), list.end()), 2);
    CHECK_EQ((--list.end())->id, 30);
}

TEST(TheRightKindOfIterator) {
    CHECK(std::bidirectional_iterator<List::iterator>);
    CHECK(std::bidirectional_iterator<List::const_iterator>);
    CHECK((std::is_convertible_v<List::iterator, List::const_iterator>));
    CHECK(!(std::is_convertible_v<List::const_iterator, List::iterator>));
    CHECK((std::is_same_v<decltype(*std::declval<const List&>().begin()), const Order&>));
}
