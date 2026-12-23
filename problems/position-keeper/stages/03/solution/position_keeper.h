#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class PositionKeeper {
public:
    // quantity: positive for a buy, negative for a sell. price: for one piece, in cents.
    std::size_t trade(const std::string& symbol, std::int64_t quantity, std::int64_t price) {
        Book& book = books_[symbol];
        change(book, [&](Book& b) { b.add(quantity, price); });
        trades_.push_back({&book, book.history.size(), false});
        book.history.push_back({quantity, price});
        return trades_.size() - 1;
    }

    // The exchange has cancelled this trade.
    bool bust(std::size_t id) {
        if (id >= trades_.size() || trades_[id].busted) return false;
        trades_[id].busted = true;
        Book& book = *trades_[id].book;
        book.history[trades_[id].index].quantity = 0;
        change(book, [](Book& b) { b.replay(); });
        return true;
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

    void set_price(const std::string& symbol, std::int64_t price) {
        change(books_[symbol], [&](Book& b) {
            b.price = price;
            b.has_price = true;
        });
    }

    // The profit if we closed the position at the current price
    std::int64_t unrealized(const std::string& symbol) const {
        const Book* book = find(symbol);
        return book ? book->unrealized() : 0;
    }

    // Realized and unrealized profit of all symbols together
    std::int64_t total() const { return total_; }

private:
    struct Lot {
        std::int64_t quantity;  // with the sign of the position
        std::int64_t price;
    };

    struct Book {
        std::deque<Lot> lots;  // still open, the oldest one first
        std::int64_t position = 0;
        std::int64_t realized = 0;
        std::int64_t cost = 0;  // sum of quantity times price of all open lots
        std::int64_t price = 0;
        bool has_price = false;
        std::vector<Lot> history;  // all trades, and quantity 0 for a cancelled one

        void add(std::int64_t quantity, std::int64_t price_paid) {
            position += quantity;
            // First close old lots with the opposite sign.
            while (quantity != 0 && !lots.empty() && (lots.front().quantity > 0) != (quantity > 0)) {
                Lot& lot = lots.front();
                const std::int64_t size = std::min(std::abs(lot.quantity), std::abs(quantity));
                const std::int64_t closed = lot.quantity > 0 ? size : -size;
                realized += closed * (price_paid - lot.price);
                cost -= closed * lot.price;
                lot.quantity -= closed;
                quantity += closed;
                if (lot.quantity == 0) lots.pop_front();
            }
            if (quantity == 0) return;
            lots.push_back({quantity, price_paid});
            cost += quantity * price_paid;
        }

        std::int64_t unrealized() const { return has_price ? position * price - cost : 0; }
        std::int64_t profit() const { return realized + unrealized(); }

        void replay() {
            lots.clear();
            position = realized = cost = 0;
            for (const Lot& t : history) add(t.quantity, t.price);
        }
    };

    struct Trade {
        Book* book;  // elements of an unordered_map never move
        std::size_t index;
        bool busted;
    };

    const Book* find(const std::string& symbol) const {
        const auto it = books_.find(symbol);
        return it == books_.end() ? nullptr : &it->second;
    }

    // Every change goes through here, so that the total is always right.
    template <class Function>
    void change(Book& book, Function function) {
        total_ -= book.profit();
        function(book);
        total_ += book.profit();
    }

    std::unordered_map<std::string, Book> books_;
    std::int64_t total_ = 0;
    std::vector<Trade> trades_;
};
