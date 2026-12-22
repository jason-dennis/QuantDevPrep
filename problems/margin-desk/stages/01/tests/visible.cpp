#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(ExampleFromTheDescription) {
    MarginDesk desk;
    desk.open_account("ann", -7'500);
    desk.set_position("ann", "X", 100);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=warning"}));
    desk.set_price("X", 90);
    desk.set_price("X", 120);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=ok"}));
    CHECK_EQ(desk.evaluate(), (Changes{}));
}

TEST(SeveralAccounts) {
    MarginDesk desk;
    desk.open_account("bob", -8'500);
    desk.open_account("ann", -7'500);
    desk.open_account("cat", 0);
    for (const char* name : {"ann", "bob", "cat"}) desk.set_position(name, "X", 100);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"ann=warning", "bob=critical"}));
}
