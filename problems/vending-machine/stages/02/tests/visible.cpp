#include <algorithm>
#include <vector>

#include "test.h"
#include "vending_machine.h"

static std::vector<int> sorted(std::vector<int> coins) {
    std::sort(coins.begin(), coins.end());
    return coins;
}

TEST(LargestCoinFirstIsWrong) {
    VendingMachine m;
    m.load("A1", "Tea", 140, 1);
    m.add_coins(50, 1);
    m.add_coins(20, 3);
    m.insert(200);
    const Sale sale = m.select("A1");
    CHECK(sale.status == Status::Sold);
    CHECK_EQ(sorted(sale.change), (std::vector<int>{20, 20, 20}));
    CHECK_EQ(m.coin_count(20), 0);
    CHECK_EQ(m.coin_count(50), 1);
    CHECK_EQ(m.coin_count(200), 1);
}

TEST(NoChangeNoSale) {
    VendingMachine m;
    m.load("A1", "Tea", 150, 1);
    m.insert(200);
    CHECK(m.select("A1").status == Status::ExactChangeOnly);
    CHECK_EQ(m.balance(), 200);
    CHECK_EQ(m.coin_count(200), 0);
    m.add_coins(50, 1);
    CHECK(m.select("A1").status == Status::Sold);
}

TEST(InsertedCoinsCanBeChange) {
    VendingMachine m;
    m.load("A1", "Tea", 100, 1);
    m.insert(20);
    m.insert(100);
    const Sale sale = m.select("A1");
    CHECK(sale.status == Status::Sold);
    CHECK_EQ(sale.change, (std::vector<int>{20}));
    CHECK_EQ(m.coin_count(100), 1);
    CHECK_EQ(m.coin_count(20), 0);
}
