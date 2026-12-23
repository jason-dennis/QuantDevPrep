#include "expenses.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    Wallet w;
    for (const char* name : {"ann", "bob", "cat"}) CHECK(w.add_person(name));
    CHECK(!w.add_person("bob"));
    CHECK(w.pay("ann", 1000, {"ann", "bob", "cat"}));
    CHECK_EQ(w.balance("ann"), 666);
    CHECK_EQ(w.balance("bob"), -333);
    CHECK(w.pay("bob", 500, {"cat"}));
    CHECK_EQ(w.balance("bob"), 167);
    CHECK_EQ(w.balance("cat"), -833);
    CHECK(!w.pay("bob", 500, {"dan"}));
}

TEST(WrongPaymentsChangeNothing) {
    Wallet w;
    w.add_person("a");
    w.add_person("b");
    CHECK(!w.pay("a", 0, {"b"}));
    CHECK(!w.pay("a", -5, {"b"}));
    CHECK(!w.pay("a", 100, {}));
    CHECK(!w.pay("x", 100, {"a"}));
    CHECK(!w.pay("a", 100, {"b", "x"}));
    CHECK(!w.pay("a", 100, {"b", "b"}));
    CHECK_EQ(w.balance("a"), 0);
    CHECK_EQ(w.balance("b"), 0);
}
