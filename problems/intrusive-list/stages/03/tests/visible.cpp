#include <optional>
#include <vector>

#include "intrusive_list.h"
#include "test.h"

namespace {
struct ByPrice {};
struct ByCustomer {};
struct Order : Link<ByPrice>, Link<ByCustomer> {
    explicit Order(int i) : id(i) {}
    int id;
};
using Price = IntrusiveList<Order, ByPrice>;
using Customer = IntrusiveList<Order, ByCustomer>;
}  // namespace

TEST(TwoLists) {
    Price price;
    Customer customer;
    {
        Order o(1);
        price.push_back(o);
        customer.push_back(o);
        Price::remove(o);
        CHECK(price.empty());
        CHECK_EQ(customer.front()->id, 1);
        CHECK(!o.Link<ByPrice>::is_linked());
        CHECK(o.Link<ByCustomer>::is_linked());
    }
    CHECK(customer.empty());
}

TEST(CopiesAreNotInTheList) {
    struct Item : Link<> {
        int id = 5;
    };
    IntrusiveList<Item> list;
    Item a;
    list.push_back(a);
    Item b = a;
    CHECK(!b.is_linked());
    b.id = 7;
    a = b;
    CHECK(a.is_linked() && !b.is_linked());
    CHECK_EQ(list.front()->id, 7);
}
