#include <string>

#include "order_gate.h"
#include "test.h"

TEST(PositionOfTheExample) {
    OrderGate gate(Limits{1'000'000, 1'000'000'000, 100});
    CHECK(gate.check({1, "X", Side::Buy, 60, 10}) == Verdict::Ok);
    CHECK(gate.check({2, "X", Side::Buy, 50, 10}) == Verdict::PositionLimit);
    CHECK(gate.check({3, "X", Side::Sell, 100, 10}) == Verdict::Ok);
    CHECK(gate.fill(1, 20));
    CHECK_EQ(gate.position("X"), 20);
    CHECK(gate.cancel(1));
    CHECK(gate.check({4, "X", Side::Buy, 80, 10}) == Verdict::Ok);
    CHECK(gate.fill(3, 100));
    CHECK_EQ(gate.position("X"), -80);
    CHECK(gate.check({5, "X", Side::Sell, 21, 10}) == Verdict::PositionLimit);
    CHECK(gate.check({6, "Y", Side::Sell, 100, 10}) == Verdict::Ok);
    CHECK_EQ(gate.position("Z"), 0);
}
