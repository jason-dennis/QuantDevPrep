#include <algorithm>
#include <array>
#include <map>
#include <random>
#include <stdexcept>
#include <vector>

#include "test.h"
#include "vending_machine.h"

namespace {
constexpr std::array<int, 6> kAll{5, 10, 20, 50, 100, 200};

// Tries every combination. Returns the fewest coins, or -1.
int brute(const std::array<int, 6>& have, int amount, std::size_t i = 0) {
    if (amount == 0) return 0;
    if (i == kAll.size()) return -1;
    int best = -1;
    for (int n = 0; n <= have[i] && n * kAll[i] <= amount; ++n) {
        const int rest = brute(have, amount - n * kAll[i], i + 1);
        if (rest >= 0 && (best < 0 || rest + n < best)) best = rest + n;
    }
    return best;
}
}  // namespace

TEST(FewestCoinsForRandomMachines) {
    std::mt19937 rng(5);
    for (int round = 0; round < 1000; ++round) {
        VendingMachine m;
        std::array<int, 6> have{};
        for (std::size_t i = 0; i < 6; ++i) {
            have[i] = static_cast<int>(rng() % 4);
            m.add_coins(kAll[i], have[i]);
        }
        const int price = static_cast<int>(rng() % 80 + 1) * 5;
        m.load("A1", "X", price, 1);
        int paid = 0;
        std::vector<int> inserted;
        while (paid < price) {
            const std::size_t i = rng() % 6;
            m.insert(kAll[i]);
            inserted.push_back(kAll[i]);
            ++have[i];
            paid += kAll[i];
        }
        const int expected = brute(have, paid - price);
        const Sale sale = m.select("A1");
        CHECK_EQ(sale.status == Status::Sold, expected >= 0);
        if (expected < 0) {
            CHECK_EQ(m.cancel(), inserted);
            continue;
        }
        CHECK_EQ(static_cast<int>(sale.change.size()), expected);
        int total = 0;
        for (const int c : sale.change) {
            total += c;
            --have[static_cast<std::size_t>(std::find(kAll.begin(), kAll.end(), c) - kAll.begin())];
        }
        CHECK_EQ(total, paid - price);
        for (std::size_t i = 0; i < 6; ++i) CHECK_EQ(m.coin_count(kAll[i]), have[i]);
    }
}

TEST(ChangeIsCheckedLast) {
    VendingMachine m;
    m.load("A1", "X", 150, 0);
    m.insert(200);
    CHECK(m.select("A1").status == Status::SoldOut);
}

TEST(OnlyRealCoinsCanBeAdded) {
    VendingMachine m;
    bool thrown = false;
    try {
        m.add_coins(25, 1);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}
