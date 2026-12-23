#include <random>
#include <string>
#include <utility>
#include <vector>

#include "price_board.h"
#include "test.h"

TEST(EmptyBoard) {
    PriceBoard b;
    CHECK_EQ(b.average(), 0);
    CHECK_EQ(b.most_expensive(), std::string());
    CHECK(b.newest(0).empty());
    CHECK(b.newest(5).empty());
    CHECK_EQ(b.price("X"), 0);
    CHECK_EQ(b.size(), 0u);
}

TEST(PriceDoesNotAddAnything) {
    PriceBoard b;
    CHECK_EQ(b.price("X"), 0);
    CHECK(!b.remove("X"));
    b.set("X", 5);
    CHECK_EQ(b.price("X"), 5);
    CHECK(b.newest(9) == std::vector<std::string>{"X"});
}

TEST(LargeSum) {
    PriceBoard b;
    for (int i = 0; i < 5; ++i) b.set(std::string(1, static_cast<char>('a' + i)), 2'000'000'000);
    CHECK_EQ(b.average(), 2'000'000'000);
}

TEST(CompareWithAList) {
    std::mt19937 random(1);
    PriceBoard b;
    std::vector<std::pair<std::string, int>> expected;
    for (int step = 0; step < 4'000; ++step) {
        // Some names are too long for the small buffer of a string.
        const std::string symbol = std::string(random() % 2 ? 0 : 30, 'x') + std::to_string(random() % 25);
        const auto it = std::ranges::find(expected, symbol, &std::pair<std::string, int>::first);
        const bool there = it != expected.end();
        CHECK_EQ(b.price(symbol), there ? it->second : 0);
        if (random() % 3) {
            const int price = 1 + static_cast<int>(random() % 20);
            b.set(symbol, price);
            if (there) it->second = price;
            else expected.emplace_back(symbol, price);
        } else {
            CHECK_EQ(b.remove(symbol), there);
            if (there) expected.erase(it);
        }
        CHECK_EQ(b.size(), expected.size());
        const std::vector<std::string> newest = b.newest(3);
        CHECK_EQ(newest.size(), std::min<std::size_t>(3, expected.size()));
        for (std::size_t i = 0; i < newest.size(); ++i) CHECK_EQ(newest[i], expected[expected.size() - 1 - i].first);
        std::string best;
        int highest = 0, sum = 0;
        for (const auto& [s, p] : expected) {
            sum += p;
            if (p > highest) {
                highest = p;
                best = s;
            }
        }
        CHECK_EQ(b.most_expensive(), best);
        CHECK_EQ(b.average(), expected.empty() ? 0 : sum / static_cast<int>(expected.size()));
    }
}
