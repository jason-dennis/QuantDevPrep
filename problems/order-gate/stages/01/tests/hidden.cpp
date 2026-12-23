#include <cstdint>
#include <initializer_list>

#include "order_gate.h"
#include "test.h"

TEST(VeryLargeNumbers) {
    OrderGate gate(Limits{INT64_MAX, INT64_MAX});
    CHECK(gate.check({1, "X", Side::Buy, INT64_MAX, 1}) == Verdict::Ok);
    CHECK(gate.check({2, "X", Side::Buy, INT64_MAX, 2}) == Verdict::TooExpensive);
    CHECK(gate.check({3, "X", Side::Buy, 4'294'967'296, 4'294'967'296}) == Verdict::TooExpensive);
    CHECK(gate.check({4, "X", Side::Buy, INT64_MIN, 1}) == Verdict::BadOrder);
    CHECK(gate.check({5, "X", Side::Buy, 1, INT64_MIN}) == Verdict::BadOrder);
}

TEST(AllSmallNumbers) {
    std::uint64_t id = 0;
    for (std::int64_t q = -1; q <= 12; ++q)
        for (std::int64_t p = -1; p <= 12; ++p)
            for (const std::int64_t value : {1, 7, 24, 60}) {
                OrderGate gate(Limits{9, value});
                const Verdict expected = q <= 0 || p <= 0  ? Verdict::BadOrder
                                         : q > 9           ? Verdict::TooLarge
                                         : q * p > value   ? Verdict::TooExpensive
                                                           : Verdict::Ok;
                CHECK(gate.check({++id, "X", Side::Sell, q, p}) == expected);
            }
}
