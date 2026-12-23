#include "expenses.h"
#include "test.h"

TEST(WeightsAndExactAmounts) {
    Wallet w;
    for (const char* name : {"ann", "bob", "cat"}) w.add_person(name);
    CHECK(w.pay("ann", 1000, {"ann", "bob", "cat"}, WeightSplit({0, 2, 1})));
    CHECK_EQ(w.balance("ann"), 1000);
    CHECK_EQ(w.balance("bob"), -667);
    CHECK_EQ(w.balance("cat"), -333);
    CHECK(w.pay("ann", 1000, {"bob", "cat"}, ExactSplit({700, 300})));
    CHECK_EQ(w.balance("bob"), -1367);
    CHECK(!w.pay("ann", 1000, {"bob", "cat"}, ExactSplit({700, 200})));
    CHECK_EQ(w.balance("ann"), 2000);
}

TEST(EqualIsTheDefault) {
    Wallet w;
    w.add_person("a");
    w.add_person("b");
    CHECK(w.pay("a", 101, {"a", "b"}));
    CHECK_EQ(w.balance("a"), 50);
    CHECK(EqualSplit().shares(5, 3) == std::vector<long>{2, 2, 1});
}
