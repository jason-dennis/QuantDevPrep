#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "position_keeper.h"
#include "test.h"

TEST(TotalIsTheSum) {
    std::mt19937 random(5);
    PositionKeeper k;
    const std::vector<std::string> symbols{"A", "B", "C", "D"};
    struct Simple {
        std::vector<std::pair<std::int64_t, std::int64_t>> trades;
        std::int64_t price = -1;
    };
    std::vector<Simple> simple(4);
    for (int step = 0; step < 3'000; ++step) {
        const std::size_t s = random() % 4;
        if (random() % 3 == 0) {
            simple[s].price = static_cast<std::int64_t>(random() % 100);
            k.set_price(symbols[s], simple[s].price);
        } else {
            const std::int64_t q = static_cast<std::int64_t>(random() % 21) - 10;
            if (q == 0) continue;
            simple[s].trades.emplace_back(q, static_cast<std::int64_t>(random() % 100));
            k.trade(symbols[s], q, simple[s].trades.back().second);
        }
        std::int64_t total = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            // All money that was paid and received, plus the value of what is left
            std::int64_t cash = 0, position = 0;
            for (const auto& [q, p] : simple[i].trades) {
                cash -= q * p;
                position += q;
            }
            if (simple[i].price >= 0)
                CHECK_EQ(k.realized(symbols[i]) + k.unrealized(symbols[i]), cash + position * simple[i].price);
            else
                CHECK_EQ(k.unrealized(symbols[i]), 0);
            total += k.realized(symbols[i]) + k.unrealized(symbols[i]);
        }
        CHECK_EQ(k.total(), total);
    }
}

TEST(PriceBeforeTheFirstTrade) {
    PositionKeeper k;
    k.set_price("X", 50);
    CHECK_EQ(k.total(), 0);
    k.trade("X", -10, 70);
    CHECK_EQ(k.unrealized("X"), 200);
    k.trade("X", 10, 70);
    CHECK_EQ(k.unrealized("X"), 0);
    CHECK_EQ(k.total(), 0);
}
