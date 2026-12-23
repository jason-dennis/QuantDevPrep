#pragma once
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

class Wallet {
public:
    // Adds a person with the balance 0. Returns false if the name is already used.
    bool add_person(const std::string& name) { return balances_.emplace(name, 0).second; }

    // payer has paid this amount for all people in the list.
    bool pay(const std::string& payer, long amount, const std::vector<std::string>& people) {
        if (!is_valid(payer, amount, people)) return false;
        const long count = static_cast<long>(people.size());
        balances_[payer] += amount;
        for (long i = 0; i < count; ++i)
            balances_[people[static_cast<std::size_t>(i)]] -= amount / count + (i < amount % count ? 1 : 0);
        return true;
    }

    // Positive: this person gets money back. Negative: this person owes money.
    long balance(const std::string& name) const {
        const auto found = balances_.find(name);
        return found == balances_.end() ? 0 : found->second;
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
