#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(ManyAccountsAndFewChanges) {
    constexpr int kAccounts = 20'000;
    MarginDesk desk;
    for (int i = 0; i < kAccounts; ++i) {
        const std::string number = std::to_string(i);
        desk.open_account("a" + number, -7'500);
        desk.set_position("a" + number, "S" + number, 100);
        desk.set_price("S" + number, 200);
    }
    CHECK(desk.evaluate().empty());
    for (int i = 0; i < 100'000; ++i) {
        const std::string number = std::to_string(i % kAccounts);
        const bool low = i / kAccounts % 2 == 0;
        desk.set_price("S" + number, low ? 100 : 200);
        CHECK_EQ(desk.evaluate(), (Changes{"a" + number + (low ? "=warning" : "=ok")}));
    }
}
