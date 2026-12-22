#include <stdexcept>

#include "test.h"
#include "vending_machine.h"

TEST(CustomersAreLockedOut) {
    VendingMachine m;
    m.load("A1", "Tea", 100, 1);
    CHECK(m.start_service());
    CHECK(!m.start_service());
    CHECK(!m.insert(100));
    CHECK(m.select("A1").status == Status::OutOfService);
    CHECK(m.select("nothing").status == Status::OutOfService);
    CHECK(m.end_service());
    CHECK(!m.end_service());
    CHECK(m.insert(100));
    CHECK(m.select("A1").status == Status::Sold);
}

TEST(NoServiceWhileSomebodyIsPaying) {
    VendingMachine m;
    m.insert(50);
    CHECK(!m.start_service());
    CHECK_EQ(m.balance(), 50);
    m.cancel();
    CHECK(m.start_service());
}

TEST(CollectLeavesSomeChange) {
    VendingMachine m;
    m.add_coins(100, 5);
    m.add_coins(20, 2);
    m.start_service();
    CHECK_EQ(m.collect(3), 200);
    CHECK_EQ(m.coin_count(100), 3);
    CHECK_EQ(m.coin_count(20), 2);
    CHECK_EQ(m.collect(3), 0);
}
