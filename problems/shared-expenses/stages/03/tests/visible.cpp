#include <vector>

#include "expenses.h"
#include "test.h"

TEST(SettleTheExample) {
    Wallet w;
    for (const char* name : {"ann", "bob", "cat", "dan"}) w.add_person(name);
    CHECK(w.settle().empty());
    w.pay("ann", 500, {"bob", "dan"}, ExactSplit({300, 200}));
    w.pay("cat", 100, {"dan"});
    CHECK(w.settle() == (std::vector<Payment>{{"bob", "ann", 300}, {"dan", "ann", 200}, {"dan", "cat", 100}}));
    CHECK_EQ(w.balance("ann"), 500);
}
