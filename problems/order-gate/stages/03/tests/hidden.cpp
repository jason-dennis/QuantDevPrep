#include <cstdint>
#include <random>
#include <vector>

#include "order_gate.h"
#include "test.h"

TEST(TheReasonBeforeTooFast) {
    OrderGate gate(Limits{10, 1'000, 10, 1, 100, 50});
    CHECK(gate.check(5, {1, "X", Side::Buy, 8, 1}) == Verdict::Ok);
    CHECK(gate.check(5, {2, "X", Side::Buy, 3, 1}) == Verdict::PositionLimit);
    CHECK(gate.check(5, {2, "X", Side::Buy, 2, 1}) == Verdict::TooFast);
    CHECK(gate.check(5, {2, "X", Side::Buy, 11, 1}) == Verdict::TooLarge);
    // The one that was too fast is not open.
    CHECK(!gate.cancel(2));
    CHECK(gate.check(105, {2, "X", Side::Buy, 2, 1}) == Verdict::Ok);
}

TEST(BlockedGate) {
    OrderGate gate(Limits{10, 1'000});
    CHECK(gate.check(1, {1, "X", Side::Buy, 5, 1}) == Verdict::Ok);
    gate.block();
    CHECK(gate.is_blocked());
    CHECK(gate.check(2, {2, "X", Side::Buy, -5, 1}) == Verdict::Blocked);
    CHECK(gate.fill(1, 3));
    CHECK(gate.cancel(1));
    CHECK_EQ(gate.position("X"), 3);
    gate.release();
    CHECK(!gate.is_blocked());
    CHECK(gate.check(3, {2, "X", Side::Buy, 5, 1}) == Verdict::Ok);
}

TEST(ReleaseForgetsTheRejections) {
    OrderGate gate(Limits{10, 1'000, 1'000, 100, 100, 3});
    const Order bad{1, "X", Side::Buy, 0, 0};
    gate.check(0, bad);
    gate.check(0, bad);
    gate.release();
    gate.check(0, bad);
    gate.check(0, bad);
    CHECK(!gate.is_blocked());
    gate.check(0, {1, "X", Side::Buy, 1, 1});
    gate.check(0, bad);
    gate.check(0, bad);
    CHECK(!gate.is_blocked());
    gate.check(0, bad);
    CHECK(gate.is_blocked());
}

TEST(CompareTheWindow) {
    std::mt19937 random(3);
    OrderGate gate(Limits{10, 1'000, INT64_MAX, 5, 20});
    std::vector<Nanos> accepted;
    Nanos now = 0;
    for (std::uint64_t id = 0; id < 20'000; ++id) {
        now += static_cast<Nanos>(random() % 5);
        std::size_t count = 0;
        for (auto it = accepted.rbegin(); it != accepted.rend() && *it > now - 20; ++it) ++count;
        const bool ok = gate.check(now, {id, "X", Side::Buy, 1, 1}) == Verdict::Ok;
        CHECK_EQ(ok, count < 5);
        if (ok) accepted.push_back(now);
    }
}
