#pragma once
#include <cstdint>
#include <string>
#include <vector>

class MarginDesk {
public:
    // cash: the money in the account, in cents. Negative if the client borrowed money
    void open_account(const std::string& account, std::int64_t cash) {
        (void)account;
        (void)cash;
    }

    // quantity: how many pieces of this symbol the account has now
    void set_position(const std::string& account, const std::string& symbol, std::int64_t quantity) {
        (void)account;
        (void)symbol;
        (void)quantity;
    }

    // price: for one piece, in cents. It counts from the next evaluate on.
    void set_price(const std::string& symbol, std::int64_t price) {
        (void)symbol;
        (void)price;
    }

    // Returns the accounts with a new status, as "account=status".
    std::vector<std::string> evaluate() { return {}; }
};
