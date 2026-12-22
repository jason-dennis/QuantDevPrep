#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(ExactLimits) {
    MarginDesk desk;
    desk.set_price("X", 100);
    desk.open_account("a", -7'000);  // exactly 30 %
    desk.open_account("b", -7'001);
    desk.open_account("c", -8'000);  // exactly 20 %
    desk.open_account("d", -8'001);
    for (const char* name : {"a", "b", "c", "d"}) desk.set_position(name, "X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"b=warning", "c=warning", "d=critical"}));
}

TEST(AccountsWithoutPositions) {
    MarginDesk desk;
    desk.open_account("debt", -1);
    desk.open_account("empty", 0);
    CHECK_EQ(desk.evaluate(), (Changes{"debt=critical"}));
    desk.open_account("debt", 0);
    CHECK_EQ(desk.evaluate(), (Changes{"debt=ok"}));
}

TEST(SeveralSymbolsAndChanges) {
    MarginDesk desk;
    desk.open_account("a", -7'500);
    desk.set_position("a", "X", 50);
    desk.set_position("a", "Y", 100);
    desk.set_price("X", 100);
    desk.set_price("Y", 50);
    CHECK_EQ(desk.evaluate(), (Changes{"a=warning"}));
    desk.set_position("a", "Y", 200);
    CHECK_EQ(desk.evaluate(), (Changes{"a=ok"}));
    desk.set_position("a", "Y", 0);
    CHECK_EQ(desk.evaluate(), (Changes{"a=critical"}));
    desk.open_account("a", 0);  // the position in X is still there
    CHECK_EQ(desk.evaluate(), (Changes{"a=ok"}));
    desk.open_account("a", -4'000);
    CHECK_EQ(desk.evaluate(), (Changes{"a=warning"}));
}

TEST(ThereAndBackIsNoChange) {
    MarginDesk desk;
    desk.open_account("a", -7'500);
    desk.set_position("a", "X", 100);
    desk.set_price("X", 200);
    CHECK_EQ(desk.evaluate(), (Changes{}));
    desk.set_price("X", 1);
    desk.set_price("X", 200);
    CHECK_EQ(desk.evaluate(), (Changes{}));
}
