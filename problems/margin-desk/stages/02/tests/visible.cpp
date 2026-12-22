#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(OneClosesTheOther) {
    MarginDesk desk;
    desk.open_account("ann", -8'100);
    desk.open_account("bob", -7'900);
    desk.set_position("ann", "X", 100);
    desk.set_position("bob", "X", 100);
    desk.set_depth("X", 25);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=closed", "bob=closed"}));
    CHECK_EQ(desk.cash("ann"), 1'900);
    CHECK_EQ(desk.cash("bob"), 1'700);
    CHECK_EQ(desk.price("X"), 92);
}

TEST(ClosedAccounts) {
    MarginDesk desk;
    desk.open_account("ann", -90);
    desk.set_position("ann", "X", 1);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=closed"}));
    CHECK_EQ(desk.price("X"), 100);
    desk.set_position("ann", "X", 5);
    CHECK_EQ(desk.evaluate(), (Changes{}));
    CHECK_EQ(desk.cash("ann"), 10);
    desk.open_account("ann", 0);
    desk.set_position("ann", "X", 5);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=ok"}));
}
