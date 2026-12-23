#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>

enum class Side { Buy, Sell };

enum class Verdict { Ok, BadOrder, TooLarge, TooExpensive, PositionLimit, TooFast, Blocked };

struct Order {
    std::uint64_t id;
    std::string symbol;
    Side side;
    std::int64_t quantity;
    std::int64_t price;
};

using Nanos = std::int64_t;

struct Limits {
    std::int64_t max_quantity;
    std::int64_t max_value;
    std::int64_t max_position = INT64_MAX;
    std::size_t max_orders = std::numeric_limits<std::size_t>::max();
    Nanos window = 1;
    int max_rejects = std::numeric_limits<int>::max();
};

class OrderGate {
public:
    explicit OrderGate(Limits limits) : limits_(limits) {}

    Verdict check(Nanos now, const Order& order) {
        if (blocked_) return Verdict::Blocked;
        while (!sent_.empty() && sent_.front() <= now - limits_.window) sent_.pop();
        Verdict verdict = judge(order);
        if (verdict == Verdict::Ok && sent_.size() >= limits_.max_orders) verdict = Verdict::TooFast;
        if (verdict == Verdict::Ok) {
            accept(order);
            sent_.push(now);
            rejects_ = 0;
        } else if (++rejects_ >= limits_.max_rejects) {
            blocked_ = true;
        }
        return verdict;
    }

    bool is_blocked() const { return blocked_; }

    void block() { blocked_ = true; }

    void release() {
        blocked_ = false;
        rejects_ = 0;
    }

    // The exchange has executed a part of this order.
    bool fill(std::uint64_t id, std::int64_t quantity) {
        const auto found = open_.find(id);
        if (found == open_.end() || quantity <= 0 || quantity > found->second.left) return false;
        OpenOrder& order = found->second;
        Book& book = *order.book;
        (order.side == Side::Buy ? book.buying : book.selling) -= quantity;
        book.position += order.side == Side::Buy ? quantity : -quantity;
        order.left -= quantity;
        if (order.left == 0) open_.erase(found);
        return true;
    }

    // The rest of this order will not be executed any more.
    bool cancel(std::uint64_t id) {
        const auto found = open_.find(id);
        if (found == open_.end()) return false;
        const OpenOrder& order = found->second;
        (order.side == Side::Buy ? order.book->buying : order.book->selling) -= order.left;
        open_.erase(found);
        return true;
    }

    std::int64_t position(const std::string& symbol) const {
        const auto found = books_.find(symbol);
        return found == books_.end() ? 0 : found->second.position;
    }

private:
    struct Book {
        std::int64_t position = 0;
        std::int64_t buying = 0;   // left in all open buy orders
        std::int64_t selling = 0;  // left in all open sell orders
    };

    struct OpenOrder {
        Book* book;  // elements of an unordered_map never move
        Side side;
        std::int64_t left;
    };

    Verdict judge(const Order& order) const {
        if (order.quantity <= 0 || order.price <= 0 || open_.contains(order.id)) return Verdict::BadOrder;
        if (order.quantity > limits_.max_quantity) return Verdict::TooLarge;
        // Divided and not multiplied, because the product can be too large for 64 bits.
        if (order.quantity > limits_.max_value / order.price) return Verdict::TooExpensive;
        const auto found = books_.find(order.symbol);
        const Book book = found == books_.end() ? Book{} : found->second;
        // The worst case: all open orders of this side are executed, and none of the other side.
        const std::int64_t room = order.side == Side::Buy ? limits_.max_position - (book.position + book.buying)
                                                          : limits_.max_position + (book.position - book.selling);
        return order.quantity > room ? Verdict::PositionLimit : Verdict::Ok;
    }

    void accept(const Order& order) {
        Book& book = books_[order.symbol];
        (order.side == Side::Buy ? book.buying : book.selling) += order.quantity;
        open_.emplace(order.id, OpenOrder{&book, order.side, order.quantity});
    }

    Limits limits_;
    std::unordered_map<std::string, Book> books_;
    std::unordered_map<std::uint64_t, OpenOrder> open_;
    std::queue<Nanos> sent_;  // the times of the accepted orders in the window
    int rejects_ = 0;         // in a row
    bool blocked_ = false;
};
