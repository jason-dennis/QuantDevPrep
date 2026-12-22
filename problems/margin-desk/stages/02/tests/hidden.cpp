#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(AllAccountsOfARoundGetTheSamePrice) {
    MarginDesk desk;
    desk.open_account("a", -9'000);
    desk.open_account("b", -9'000);
    desk.set_position("a", "X", 100);
    desk.set_position("b", "X", 100);
    desk.set_depth("X", 150);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"a=closed", "b=closed"}));
    CHECK_EQ(desk.cash("a"), 1'000);
    CHECK_EQ(desk.cash("b"), 1'000);
    CHECK_EQ(desk.price("X"), 99);  // 200 / 150, not twice 100 / 150
}

TEST(OverSeveralSymbols) {
    MarginDesk desk;
    desk.open_account("a", -950);
    desk.set_position("a", "X", 10);
    desk.open_account("b", -1'500);
    desk.set_position("b", "X", 10);
    desk.set_position("b", "Y", 10);
    desk.open_account("c", -650);
    desk.set_position("c", "Y", 10);
    desk.set_depth("X", 1);
    desk.set_depth("Y", 1);
    desk.set_price("X", 100);
    desk.set_price("Y", 100);
    // The sale of a pulls X down to 90, and that is a warning for b.
    CHECK_EQ(desk.evaluate(), (Changes{"a=closed", "b=warning"}));
    // Now b is closed too, and its sale of Y is a warning for c.
    desk.set_price("X", 80);
    CHECK_EQ(desk.evaluate(), (Changes{"b=closed", "c=warning"}));
    CHECK_EQ(desk.price("X"), 70);
    CHECK_EQ(desk.price("Y"), 90);
}

TEST(ThePriceStaysAboveZero) {
    MarginDesk desk;
    desk.open_account("a", -1'000'000);
    desk.set_position("a", "X", 1'000);
    desk.set_position("a", "Z", 1'000);
    desk.set_depth("X", 1);
    desk.set_depth("Z", 1);
    desk.set_price("X", 100);
    CHECK_EQ(desk.evaluate(), (Changes{"a=closed"}));
    CHECK_EQ(desk.price("X"), 1);
    CHECK_EQ(desk.price("Z"), 0);
}

TEST(PricesWaitForTheEvaluation) {
    MarginDesk desk;
    desk.set_price("X", 100);
    desk.evaluate();
    desk.set_price("X", 50);
    CHECK_EQ(desk.price("X"), 100);
    desk.evaluate();
    CHECK_EQ(desk.price("X"), 50);
}

TEST(OpenedAndClosedAgain) {
    MarginDesk desk;
    desk.set_price("X", 100);
    desk.open_account("a", -95);
    desk.set_position("a", "X", 1);
    CHECK_EQ(desk.evaluate(), (Changes{"a=closed"}));
    desk.open_account("a", -95);
    desk.set_position("a", "X", 1);
    CHECK_EQ(desk.evaluate(), (Changes{}));  // closed before and closed now
    CHECK_EQ(desk.cash("a"), 5);
}

TEST(LongChain) {
    MarginDesk desk;
    // Each account falls only because of the one before it.
    constexpr int kAccounts = 300;
    desk.set_depth("X", 100);
    desk.set_price("X", 1'000);
    for (int i = 0; i < kAccounts; ++i) {
        const std::string name = "a" + std::to_string(1'000 + i);
        desk.open_account(name, -80'001 + 80 * i);
        desk.set_position(name, "X", 100);
    }
    CHECK_EQ(desk.evaluate().size(), static_cast<std::size_t>(kAccounts));
    CHECK_EQ(desk.price("X"), 1'000 - kAccounts);
}
