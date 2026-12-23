#include <string>
#include <vector>

#include "expenses.h"
#include "test.h"

TEST(CentsThatAreLeft) {
    Wallet w;
    for (const char* name : {"a", "b", "c", "d"}) w.add_person(name);
    CHECK(w.pay("d", 3, {"c", "b", "a", "d"}));
    CHECK_EQ(w.balance("c"), -1);
    CHECK_EQ(w.balance("b"), -1);
    CHECK_EQ(w.balance("a"), -1);
    CHECK_EQ(w.balance("d"), 3);
}

TEST(PayOnlyForYourself) {
    Wallet w;
    w.add_person("a");
    CHECK(w.pay("a", 700, {"a"}));
    CHECK_EQ(w.balance("a"), 0);
    CHECK_EQ(w.balance("nobody"), 0);
}

TEST(TheSumIsAlwaysZero) {
    Wallet w;
    std::vector<std::string> names;
    for (int i = 0; i < 7; ++i) names.push_back(std::string(1, static_cast<char>('a' + i)));
    for (const std::string& n : names) w.add_person(n);
    for (int i = 1; i < 500; ++i) {
        const std::vector<std::string> people(names.begin() + i % 3, names.begin() + 4 + i % 4);
        CHECK(w.pay(names[static_cast<std::size_t>(i % 7)], i * 37, people));
        long sum = 0;
        for (const std::string& n : names) sum += w.balance(n);
        CHECK_EQ(sum, 0);
    }
}
