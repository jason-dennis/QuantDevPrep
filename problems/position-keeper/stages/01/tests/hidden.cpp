#include <cstdint>
#include <deque>
#include <random>
#include <string>

#include "position_keeper.h"
#include "test.h"

// One entry for every single piece
TEST(ComparePieceByPiece) {
    std::mt19937 random(2);
    for (int round = 0; round < 60; ++round) {
        PositionKeeper k;
        std::deque<std::int64_t> open[2];
        std::int64_t position[2]{}, realized[2]{};
        for (int step = 0; step < 80; ++step) {
            const std::size_t s = random() % 2;
            const std::int64_t price = static_cast<std::int64_t>(random() % 50);
            const std::int64_t quantity = (random() % 2 ? 1 : -1) * static_cast<std::int64_t>(1 + random() % 12);
            const std::int64_t sign = quantity > 0 ? 1 : -1;
            for (std::int64_t i = 0; i < quantity * sign; ++i) {
                if (position[s] * sign < 0) {
                    realized[s] += -sign * (price - open[s].front());
                    open[s].pop_front();
                } else {
                    open[s].push_back(price);
                }
                position[s] += sign;
            }
            k.trade(s ? "A" : "B", quantity, price);
            CHECK_EQ(k.position(s ? "A" : "B"), position[s]);
            CHECK_EQ(k.realized(s ? "A" : "B"), realized[s]);
        }
    }
}

TEST(ManyOpenTrades) {
    PositionKeeper k;
    for (int i = 0; i < 300'000; ++i) k.trade("X", 1, i);
    for (int i = 0; i < 300'000; ++i) k.trade("X", -1, i + 2);
    CHECK_EQ(k.position("X"), 0);
    CHECK_EQ(k.realized("X"), 600'000);
}

TEST(LargeNumbers) {
    PositionKeeper k;
    k.trade("X", 3'000'000'000, 1'000);
    k.trade("X", -3'000'000'000, 1'500);
    CHECK_EQ(k.realized("X"), 1'500'000'000'000);
}
