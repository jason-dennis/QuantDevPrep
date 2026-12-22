#include "order_book.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

void OrderBook::check(const Order& order) const {
    if (order.quantity <= 0) throw std::invalid_argument("quantity must be positive");
    if (locations_.contains(order.id)) throw std::invalid_argument("order id is in use");
}

void OrderBook::rest(const Order& order, Quantity left, Quantity display) {
    Level& level = order.side == Side::Buy ? bids_[order.price] : asks_[order.price];
    const Quantity visible = std::min(left, display);
    level.queue.push_back({order.id, visible, left - visible, display});
    level.volume += visible;
    locations_[order.id] = {order.side, order.price, std::prev(level.queue.end())};
}

template <class Levels>
bool OrderBook::crosses(const Order& order, const Levels& levels, Price level) {
    // The levels are sorted best first, so "not worse than the limit" is the
    // same question on both sides.
    return !levels.key_comp()(order.price, level);
}

template <class Levels>
std::vector<Trade> OrderBook::match(const Order& order, Quantity& left, Levels& levels) {
    std::vector<Trade> trades;
    while (left > 0 && !levels.empty()) {
        const auto best = levels.begin();
        if (!crosses(order, levels, best->first)) break;
        Level& level = best->second;
        Resting& oldest = level.queue.front();
        const Quantity traded = std::min(left, oldest.quantity);
        trades.push_back({oldest.id, order.id, best->first, traded});
        left -= traded;
        oldest.quantity -= traded;
        level.volume -= traded;
        if (oldest.quantity > 0) break;
        if (oldest.hidden > 0) {
            // Show the next slice. It has lost its place in the queue.
            oldest.quantity = std::min(oldest.hidden, oldest.display);
            oldest.hidden -= oldest.quantity;
            level.volume += oldest.quantity;
            level.queue.splice(level.queue.end(), level.queue, level.queue.begin());
            continue;
        }
        locations_.erase(oldest.id);
        level.queue.pop_front();
        if (level.queue.empty()) levels.erase(best);
    }
    return trades;
}

template <class Levels>
bool OrderBook::can_fill(const Order& order, const Levels& levels) {
    Quantity missing = order.quantity;
    for (const auto& [price, level] : levels) {
        if (!crosses(order, levels, price)) break;
        missing -= level.volume;
        for (const Resting& r : level.queue) missing -= r.hidden;
        if (missing <= 0) return true;
    }
    return false;
}

std::vector<Trade> OrderBook::submit(const Order& order, TimeInForce tif) {
    check(order);
    if (tif == TimeInForce::FOK) {
        const bool possible =
            order.side == Side::Buy ? can_fill(order, asks_) : can_fill(order, bids_);
        if (!possible) return {};
    }
    Quantity left = order.quantity;
    std::vector<Trade> trades =
        order.side == Side::Buy ? match(order, left, asks_) : match(order, left, bids_);
    if (left > 0 && tif == TimeInForce::Day) rest(order, left, left);
    return trades;
}

std::vector<Trade> OrderBook::submit_iceberg(const Order& order, Quantity display) {
    check(order);
    if (display <= 0) throw std::invalid_argument("display must be positive");
    Quantity left = order.quantity;
    std::vector<Trade> trades =
        order.side == Side::Buy ? match(order, left, asks_) : match(order, left, bids_);
    if (left > 0) rest(order, left, display);
    return trades;
}

bool OrderBook::cancel(OrderId id) {
    const auto it = locations_.find(id);
    if (it == locations_.end()) return false;
    const Location where = it->second;
    locations_.erase(it);
    const auto remove = [&](auto& levels) {
        const auto level = levels.find(where.price);
        level->second.volume -= where.position->quantity;
        level->second.queue.erase(where.position);
        if (level->second.queue.empty()) levels.erase(level);
    };
    if (where.side == Side::Buy) remove(bids_);
    else remove(asks_);
    return true;
}

std::optional<Price> OrderBook::best(Side side) const {
    if (side == Side::Buy) return bids_.empty() ? std::nullopt : std::optional(bids_.begin()->first);
    return asks_.empty() ? std::nullopt : std::optional(asks_.begin()->first);
}

Quantity OrderBook::volume_at(Side side, Price price) const {
    const auto volume = [price](const auto& levels) -> Quantity {
        const auto it = levels.find(price);
        return it == levels.end() ? 0 : it->second.volume;
    };
    return side == Side::Buy ? volume(bids_) : volume(asks_);
}
