#include "order_gate.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    OrderGate gate(Limits{1'000, 50'000});
    CHECK(gate.check({1, "X", Side::Buy, 100, 500}) == Verdict::Ok);
    CHECK(gate.check({2, "X", Side::Buy, 100, 501}) == Verdict::TooExpensive);
    CHECK(gate.check({3, "X", Side::Sell, 1'001, 1}) == Verdict::TooLarge);
    CHECK(gate.check({4, "X", Side::Sell, 1'001, 0}) == Verdict::BadOrder);
}
