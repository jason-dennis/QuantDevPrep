#pragma once
#include <string>
#include <vector>

class Wallet {
public:
    // Adds a person with the balance 0. Returns false if the name is already used.
    bool add_person(const std::string& name) {
        (void)name;
        return false;
    }

    // payer has paid this amount for all people in the list.
    bool pay(const std::string& payer, long amount, const std::vector<std::string>& people) {
        (void)payer;
        (void)amount;
        (void)people;
        return false;
    }

    // Positive: this person gets money back. Negative: this person owes money.
    long balance(const std::string& name) const {
        (void)name;
        return 0;
    }
};
