#include <stdexcept>

#include "test.h"
#include "vending_machine.h"

TEST(CollectOnlyInService) {
    VendingMachine m;
    m.add_coins(100, 5);
    bool thrown = false;
    try {
        m.collect(0);
    } catch (const std::logic_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(m.coin_count(100), 5);
}

TEST(MoneyFromSalesCanBeCollected) {
    VendingMachine m;
    m.load("A1", "Tea", 120, 2);
    m.insert(100);
    m.insert(20);
    m.select("A1");
    CHECK(m.start_service());
    m.load("A2", "Milk", 50, 1);
    m.add_coins(5, 4);
    CHECK(m.cancel().empty());
    CHECK_EQ(m.collect(0), 140);
    CHECK_EQ(m.collect(0), 0);
    CHECK(m.end_service());
    m.insert(50);
    CHECK(m.select("A2").status == Status::Sold);
}
