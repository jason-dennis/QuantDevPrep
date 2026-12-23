#include <map>
#include <random>
#include <string>
#include <vector>

#include "expenses.h"
#include "test.h"

TEST(CompareWithTheRules) {
    std::mt19937 random(3);
    for (int round = 0; round < 200; ++round) {
        Wallet w;
        std::map<std::string, long> balance;
        std::vector<std::string> names;
        for (int i = 0; i < 8; ++i) names.push_back("p" + std::to_string(i));
        for (const std::string& n : names) w.add_person(n);
        for (int i = 0; i < 6; ++i)
            w.pay(names[random() % 8], 1 + static_cast<long>(random() % 9), {names[random() % 8]});
        for (const std::string& n : names) balance[n] = w.balance(n);
        for (const Payment& p : w.settle()) {
            std::string from, to;
            for (const std::string& n : names) {
                if (balance[n] < 0 && (from.empty() || balance[n] < balance[from])) from = n;
                if (balance[n] > 0 && (to.empty() || balance[n] > balance[to])) to = n;
            }
            CHECK(p == (Payment{from, to, std::min(-balance[from], balance[to])}));
            balance[from] += p.amount;
            balance[to] -= p.amount;
        }
        for (const std::string& n : names) CHECK_EQ(balance[n], 0);
    }
}

TEST(ManyPeople) {
    constexpr int kPeople = 100'000;
    Wallet w;
    for (int i = 0; i < kPeople; ++i) w.add_person(std::to_string(i));
    for (int i = 0; i < kPeople; i += 2) w.pay(std::to_string(i), 1 + i % 977, {std::to_string(i + 1)});
    const std::vector<Payment> payments = w.settle();
    CHECK(payments.size() >= kPeople / 2 && payments.size() < kPeople);
}
