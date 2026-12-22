#pragma once
#include <optional>
#include <vector>

#include "types.h"

class OrderBook {
public:
    std::vector<Trade> submit(const Order& order);
    bool cancel(OrderId id);

    std::optional<Price> best(Side side) const;
    Quantity volume_at(Side side, Price price) const;
};
