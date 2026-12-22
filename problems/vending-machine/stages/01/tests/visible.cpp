#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

#include "test.h"
#include "vending_machine.h"

static std::vector<int> sorted(std::vector<int> coins) {
    std::sort(coins.begin(), coins.end());
    return coins;
}

TEST(SellsAndGivesChange) {
    VendingMachine m;
    m.load("A1", "Water", 130, 5);
    CHECK(m.insert(200));
    const Sale sale = m.select("A1");
    CHECK(sale.status == Status::Sold);
    CHECK_EQ(sale.product, "Water");
    CHECK_EQ(sorted(sale.change), (std::vector<int>{20, 50}));
    CHECK_EQ(m.balance(), 0);
}

TEST(FailedSaleKeepsTheMoney) {
    VendingMachine m;
    m.load("A1", "Water", 130, 0);
    m.load("A2", "Juice", 250, 1);
    m.insert(100);
    CHECK(m.select("B9").status == Status::UnknownSlot);
    CHECK(m.select("A1").status == Status::SoldOut);
    CHECK(m.select("A2").status == Status::NotEnoughMoney);
    CHECK_EQ(m.balance(), 100);
}

TEST(CancelReturnsTheSameCoins) {
    VendingMachine m;
    for (const int coin : {10, 50, 10}) m.insert(coin);
    CHECK_EQ(m.cancel(), (std::vector<int>{10, 50, 10}));
    CHECK_EQ(m.balance(), 0);
    CHECK(m.cancel().empty());
}

TEST(UnknownCoins) {
    VendingMachine m;
    for (const int coin : {0, 1, 25, -5, 500}) CHECK(!m.insert(coin));
    CHECK_EQ(m.balance(), 0);
}
