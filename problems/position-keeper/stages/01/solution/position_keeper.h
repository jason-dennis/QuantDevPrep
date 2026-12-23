#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>

class PositionKeeper {
public:
    // quantity: positive for a buy, negative for a sell. price: for one piece, in cents.
    void trade(const std::string& symbol, std::int64_t quantity, std::int64_t price) {
        books_[symbol].add(quantity, price);
    }

    // How many pieces the trader has. Negative after selling more than they had.
    std::int64_t position(const std::string& symbol) const {
        const Book* book = find(symbol);
        return book ? book->position : 0;
    }

    // The profit of all pieces that were bought and sold, in cents
    std::int64_t realized(const std::string& symbol) const {
        const Book* book = find(symbol);
        return book ? book->realized : 0;
    }

private:
    struct Lot {
        std::int64_t quantity;  // with the sign of the position
        std::int64_t price;
    };

    struct Book {
        std::deque<Lot> lots;  // still open, the oldest one first
        std::int64_t position = 0;
        std::int64_t realized = 0;

        void add(std::int64_t quantity, std::int64_t price_paid) {
            position += quantity;
            // First close old lots with the opposite sign.
            while (quantity != 0 && !lots.empty() && (lots.front().quantity > 0) != (quantity > 0)) {
                Lot& lot = lots.front();
                const std::int64_t size = std::min(std::abs(lot.quantity), std::abs(quantity));
                const std::int64_t closed = lot.quantity > 0 ? size : -size;
                realized += closed * (price_paid - lot.price);
                lot.quantity -= closed;
                quantity += closed;
                if (lot.quantity == 0) lots.pop_front();
            }
            if (quantity == 0) return;
            lots.push_back({quantity, price_paid});
        }
    };

    const Book* find(const std::string& symbol) const {
        const auto it = books_.find(symbol);
        return it == books_.end() ? nullptr : &it->second;
    }

    std::unordered_map<std::string, Book> books_;
};
