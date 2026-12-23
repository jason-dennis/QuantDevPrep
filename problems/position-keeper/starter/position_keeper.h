#pragma once
#include <cstdint>
#include <string>

class PositionKeeper {
public:
    // quantity: positive for a buy, negative for a sell. price: for one piece, in cents.
    void trade(const std::string& symbol, std::int64_t quantity, std::int64_t price) {
        (void)symbol;
        (void)quantity;
        (void)price;
    }

    // How many pieces the trader has. Negative after selling more than they had.
    std::int64_t position(const std::string& symbol) const {
        (void)symbol;
        return 0;
    }

    // The profit of all pieces that were bought and sold, in cents
    std::int64_t realized(const std::string& symbol) const {
        (void)symbol;
        return 0;
    }
};
