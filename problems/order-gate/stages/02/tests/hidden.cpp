#include <cstdint>
#include <map>
#include <random>
#include <string>

#include "order_gate.h"
#include "test.h"

TEST(FillsAndCancelsThatAreWrong) {
    OrderGate gate(Limits{100, 100'000, 50});
    CHECK(!gate.fill(1, 1));
    CHECK(!gate.cancel(1));
    CHECK(gate.check({1, "X", Side::Buy, 10, 1}) == Verdict::Ok);
    CHECK(gate.check({1, "Y", Side::Buy, 10, 1}) == Verdict::BadOrder);
    CHECK(!gate.fill(1, 0));
    CHECK(!gate.fill(1, -3));
    CHECK(!gate.fill(1, 11));
    CHECK(gate.fill(1, 4));
    CHECK(!gate.fill(1, 7));
    CHECK(gate.fill(1, 6));
    CHECK(!gate.fill(1, 1));
    CHECK(!gate.cancel(1));
    CHECK_EQ(gate.position("X"), 10);
    CHECK(gate.check({1, "Y", Side::Buy, 10, 1}) == Verdict::Ok);
}

TEST(WithoutAPositionLimit) {
    OrderGate gate(Limits{INT64_MAX, INT64_MAX});
    CHECK(gate.check({1, "X", Side::Buy, INT64_MAX, 1}) == Verdict::Ok);
    CHECK(gate.check({2, "X", Side::Buy, 1, 1}) == Verdict::PositionLimit);
    CHECK(gate.check({3, "X", Side::Sell, INT64_MAX, 1}) == Verdict::Ok);
    CHECK(gate.fill(1, INT64_MAX));
    CHECK(gate.check({4, "X", Side::Buy, 1, 1}) == Verdict::PositionLimit);
}

TEST(CompareWithAllOpenOrders) {
    struct Open {
        std::string symbol;
        Side side;
        std::int64_t left;
    };
    std::mt19937 random(12);
    OrderGate gate(Limits{40, 1'000'000, 100});
    std::map<std::uint64_t, Open> open;
    std::map<std::string, std::int64_t> position;
    for (int step = 0; step < 20'000; ++step) {
        const std::uint64_t id = random() % 30;
        const auto it = open.find(id);
        const std::int64_t quantity = static_cast<std::int64_t>(random() % 45);
        if (random() % 2) {
            const Order order{id, random() % 2 ? "A" : "B", random() % 2 ? Side::Buy : Side::Sell, quantity, 5};
            std::int64_t worst = quantity + (order.side == Side::Buy ? 1 : -1) * position[order.symbol];
            for (const auto& [i, o] : open)
                if (o.symbol == order.symbol && o.side == order.side) worst += o.left;
            const Verdict expected = quantity == 0 || it != open.end() ? Verdict::BadOrder
                                     : quantity > 40                   ? Verdict::TooLarge
                                     : worst > 100                     ? Verdict::PositionLimit
                                                                       : Verdict::Ok;
            CHECK(gate.check(order) == expected);
            if (expected == Verdict::Ok) open[id] = {order.symbol, order.side, quantity};
        } else if (random() % 3 == 0) {
            CHECK_EQ(gate.cancel(id), it != open.end());
            if (it != open.end()) open.erase(it);
        } else {
            const bool expected = it != open.end() && quantity > 0 && quantity <= it->second.left;
            CHECK_EQ(gate.fill(id, quantity), expected);
            if (!expected) continue;
            position[it->second.symbol] += it->second.side == Side::Buy ? quantity : -quantity;
            if ((it->second.left -= quantity) == 0) open.erase(it);
        }
        for (const char* s : {"A", "B"}) {
            CHECK_EQ(gate.position(s), position[s]);
            CHECK(position[s] <= 100 && position[s] >= -100);
        }
    }
}
