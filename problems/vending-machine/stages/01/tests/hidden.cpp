#include <stdexcept>
#include <vector>

#include "test.h"
#include "vending_machine.h"

TEST(ExactMoneyGivesNoChange) {
    VendingMachine m;
    m.load("A1", "Gum", 15, 1);
    m.insert(10);
    m.insert(5);
    CHECK(m.select("A1").change.empty());
    m.insert(20);
    const Sale second = m.select("A1");
    CHECK(second.status == Status::SoldOut);
    CHECK_EQ(second.product, "");
}

TEST(ChangeUsesFewCoins) {
    VendingMachine m;
    m.load("A1", "Gum", 5, 1);
    m.insert(200);
    m.insert(200);
    const std::vector<int> change = m.select("A1").change;
    CHECK_EQ(change.size(), 6u);  // 200 + 100 + 50 + 20 + 20 + 5
    int total = 0;
    for (const int c : change) total += c;
    CHECK_EQ(total, 395);
}

TEST(LoadingReplacesTheSlot) {
    VendingMachine m;
    m.load("A1", "Old", 100, 3);
    m.load("A1", "New", 50, 1);
    m.insert(50);
    CHECK_EQ(m.select("A1").product, "New");
}

TEST(BadLoadsAreRejected) {
    const auto rejected = [](int price, int count) {
        VendingMachine m;
        try {
            m.load("A1", "X", price, count);
        } catch (const std::invalid_argument&) {
            return true;
        }
        return false;
    };
    CHECK(rejected(0, 1));
    CHECK(rejected(-5, 1));
    CHECK(rejected(12, 1));
    CHECK(rejected(10, -1));
    CHECK(!rejected(10, 0));
}
