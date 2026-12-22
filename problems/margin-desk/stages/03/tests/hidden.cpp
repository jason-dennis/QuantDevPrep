#include <string>
#include <vector>

#include "margin_desk.h"
#include "test.h"

using Changes = std::vector<std::string>;

TEST(ManyRoundsInOneEvaluation) {
    // Account i holds the symbols i and i + 1. Each one pulls down the next.
    constexpr int kAccounts = 20'000;
    MarginDesk desk;
    for (int i = 0; i <= kAccounts; ++i) {
        desk.set_depth("S" + std::to_string(i), 1);
        desk.set_price("S" + std::to_string(i), 100);
    }
    for (int i = 0; i < kAccounts; ++i) {
        const std::string name = "a" + std::to_string(i);
        desk.open_account(name, i == 0 ? -1'601 : -1'590);
        desk.set_position(name, "S" + std::to_string(i), 10);
        desk.set_position(name, "S" + std::to_string(i + 1), 10);
    }
    CHECK_EQ(desk.evaluate().size(), static_cast<std::size_t>(kAccounts));
    CHECK_EQ(desk.price("S0"), 90);
    CHECK_EQ(desk.price("S1"), 80);
}

TEST(PositionsThatAreGoneDoNotCount) {
    MarginDesk desk;
    for (int i = 0; i < 20'000; ++i) {
        const std::string name = "a" + std::to_string(i);
        desk.open_account(name, 0);
        desk.set_position(name, "X", 1);
        desk.set_position(name, "X", 0);
    }
    desk.open_account("b", -75);
    desk.set_position("b", "X", 1);
    for (int i = 0; i < 100'000; ++i) {
        desk.set_price("X", i % 2 ? 100 : 200);
        CHECK_EQ(desk.evaluate().size(), i == 0 ? 0u : 1u);
    }
}
