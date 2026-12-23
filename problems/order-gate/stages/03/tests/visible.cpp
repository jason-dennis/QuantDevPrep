#include "order_gate.h"
#include "test.h"

TEST(SpeedAndBlocking) {
    OrderGate gate(Limits{100, 100'000, 100'000, 2, 100, 3});
    std::uint64_t id = 0;
    const auto good = [&] { return Order{++id, "X", Side::Buy, 1, 1}; };
    const Order bad{999, "X", Side::Buy, 0, 1};
    CHECK(gate.check(0, good()) == Verdict::Ok);
    CHECK(gate.check(50, good()) == Verdict::Ok);
    CHECK(gate.check(99, good()) == Verdict::TooFast);
    CHECK(gate.check(100, good()) == Verdict::Ok);
    CHECK(gate.check(110, bad) == Verdict::BadOrder);
    CHECK(gate.check(120, good()) == Verdict::TooFast);
    CHECK(!gate.is_blocked());
    CHECK(gate.check(130, bad) == Verdict::BadOrder);
    CHECK(gate.is_blocked());
    CHECK(gate.check(500, good()) == Verdict::Blocked);
    gate.release();
    CHECK(gate.check(500, good()) == Verdict::Ok);
}
