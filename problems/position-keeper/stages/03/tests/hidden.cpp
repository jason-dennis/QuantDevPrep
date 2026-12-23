#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "position_keeper.h"
#include "test.h"

TEST(AsIfItNeverHappened) {
    std::mt19937 random(6);
    for (int round = 0; round < 40; ++round) {
        struct T {
            std::string symbol;
            std::int64_t quantity, price;
            bool busted;
        };
        std::vector<T> trades;
        PositionKeeper k;
        std::int64_t prices[3]{-1, -1, -1};
        for (int step = 0; step < 60; ++step) {
            const auto choice = random() % 5;
            if (choice == 0) {
                const std::size_t id = random() % (trades.size() + 2);
                const bool expected = id < trades.size() && !trades[id].busted;
                CHECK_EQ(k.bust(id), expected);
                if (expected) trades[id].busted = true;
            } else if (choice == 1) {
                const std::size_t s = random() % 3;
                prices[s] = static_cast<std::int64_t>(random() % 100);
                k.set_price(std::string(1, static_cast<char>('A' + s)), prices[s]);
            } else {
                const std::string symbol(1, static_cast<char>('A' + random() % 3));
                const std::int64_t q = (random() % 2 ? 1 : -1) * static_cast<std::int64_t>(1 + random() % 9);
                const std::int64_t p = static_cast<std::int64_t>(random() % 100);
                CHECK_EQ(k.trade(symbol, q, p), trades.size());
                trades.push_back({symbol, q, p, false});
            }
            PositionKeeper fresh;
            for (const T& t : trades)
                if (!t.busted) fresh.trade(t.symbol, t.quantity, t.price);
            for (std::size_t s = 0; s < 3; ++s)
                if (prices[s] >= 0) fresh.set_price(std::string(1, static_cast<char>('A' + s)), prices[s]);
            for (const char* symbol : {"A", "B", "C"}) {
                CHECK_EQ(k.position(symbol), fresh.position(symbol));
                CHECK_EQ(k.realized(symbol), fresh.realized(symbol));
                CHECK_EQ(k.unrealized(symbol), fresh.unrealized(symbol));
            }
            CHECK_EQ(k.total(), fresh.total());
        }
    }
}

TEST(OtherSymbolsDoNotCostTime) {
    PositionKeeper k;
    for (int i = 0; i < 300'000; ++i) k.trade("BIG", 1, i);
    for (int i = 0; i < 100'000; ++i) {
        const std::string symbol = "S" + std::to_string(i % 20'000);
        CHECK(k.bust(k.trade(symbol, 5, 10)));
    }
    CHECK_EQ(k.position("BIG"), 300'000);
    CHECK_EQ(k.position("S7"), 0);
}
