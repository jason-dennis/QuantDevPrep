#pragma once
#include <optional>
#include <vector>

#include "types.h"

class OrderBook {
public:
    // Adds an order. Returns the trades that it caused.
    std::vector<Trade> submit(const Order& order);
    // Removes a waiting order. Returns false if there is none with this id.
    bool cancel(OrderId id);

    // The highest buy price or the lowest sell price. nullopt if this side is empty.
    std::optional<Price> best(Side side) const;
    // The total quantity waiting on this side at exactly this price.
    Quantity volume_at(Side side, Price price) const;
};
