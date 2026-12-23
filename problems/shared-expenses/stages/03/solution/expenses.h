#pragma once
#include <algorithm>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

// One way to divide an amount.
class Split {
public:
    virtual ~Split() = default;
    // One share for every person, or nullopt if it is not possible.
    virtual std::optional<std::vector<long>> shares(long amount, std::size_t people) const = 0;
};

class WeightSplit : public Split {
public:
    explicit WeightSplit(std::vector<int> weights) : weights_(std::move(weights)) {}

    std::optional<std::vector<long>> shares(long amount, std::size_t people) const override {
        long total = 0;
        for (const int w : weights_) {
            if (w < 0) return std::nullopt;
            total += w;
        }
        if (weights_.size() != people || total == 0) return std::nullopt;
        std::vector<long> result;
        for (const int w : weights_) result.push_back(amount * w / total);
        // Rounding down leaves fewer cents than there are people with a weight.
        long left = amount - std::accumulate(result.begin(), result.end(), 0L);
        for (std::size_t i = 0; left > 0; ++i)
            if (weights_[i] > 0) {
                ++result[i];
                --left;
            }
        return result;
    }

private:
    std::vector<int> weights_;
};

class EqualSplit : public Split {
public:
    std::optional<std::vector<long>> shares(long amount, std::size_t people) const override {
        return WeightSplit(std::vector<int>(people, 1)).shares(amount, people);
    }
};

class ExactSplit : public Split {
public:
    explicit ExactSplit(std::vector<long> amounts) : amounts_(std::move(amounts)) {}

    std::optional<std::vector<long>> shares(long amount, std::size_t people) const override {
        long total = 0;
        for (const long a : amounts_) {
            if (a < 0) return std::nullopt;
            total += a;
        }
        if (amounts_.size() != people || total != amount) return std::nullopt;
        return amounts_;
    }

private:
    std::vector<long> amounts_;
};

struct Payment {
    std::string from;
    std::string to;
    long amount;

    bool operator==(const Payment&) const = default;
};

class Wallet {
public:
    // Adds a person with the balance 0. Returns false if the name is already used.
    bool add_person(const std::string& name) { return balances_.emplace(name, 0).second; }

    // payer has paid this amount for all people in the list.
    bool pay(const std::string& payer, long amount, const std::vector<std::string>& people,
             const Split& split = EqualSplit()) {
        if (!is_valid(payer, amount, people)) return false;
        const auto shares = split.shares(amount, people.size());
        if (!shares) return false;
        balances_[payer] += amount;
        for (std::size_t i = 0; i < people.size(); ++i) balances_[people[i]] -= (*shares)[i];
        return true;
    }

    // Positive: this person gets money back. Negative: this person owes money.
    long balance(const std::string& name) const {
        const auto found = balances_.find(name);
        return found == balances_.end() ? 0 : found->second;
    }

    // Payments that bring all balances to 0.
    std::vector<Payment> settle() const {
        // The largest amount first, and equal ones by name.
        struct Later {
            bool operator()(const std::pair<long, std::string>& a, const std::pair<long, std::string>& b) const {
                return a.first != b.first ? a.first < b.first : a.second > b.second;
            }
        };
        using Queue = std::priority_queue<std::pair<long, std::string>, std::vector<std::pair<long, std::string>>, Later>;
        Queue owes;
        Queue gets;
        for (const auto& [name, balance] : balances_) {
            if (balance < 0) owes.emplace(-balance, name);
            if (balance > 0) gets.emplace(balance, name);
        }
        std::vector<Payment> payments;
        while (!owes.empty()) {
            const auto [debt, from] = owes.top();
            const auto [credit, to] = gets.top();
            owes.pop();
            gets.pop();
            const long amount = std::min(debt, credit);
            payments.push_back({from, to, amount});
            if (debt > amount) owes.emplace(debt - amount, from);
            if (credit > amount) gets.emplace(credit - amount, to);
        }
        return payments;
    }

private:
    bool is_valid(const std::string& payer, long amount, const std::vector<std::string>& people) const {
        if (amount <= 0 || people.empty() || !balances_.contains(payer)) return false;
        std::set<std::string> seen;
        for (const std::string& name : people)
            if (!balances_.contains(name) || !seen.insert(name).second) return false;
        return true;
    }

    std::map<std::string, long> balances_;
};
