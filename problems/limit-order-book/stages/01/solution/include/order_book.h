#pragma once
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "types.h"

class OrderBook {
public:
    std::vector<Trade> submit(const Order& order);
    bool cancel(OrderId id);

    std::optional<Price> best(Side side) const;
    Quantity volume_at(Side side, Price price) const;

private:
    struct Resting {
        OrderId id;
        Quantity quantity;
    };
    struct Level {
        std::list<Resting> queue;  // oldest first
        Quantity volume = 0;       // sum over the queue, so nobody has to add it up
    };
    struct Location {
        Side side;
        Price price;
        std::list<Resting>::iterator position;
    };
    // Best price first on both sides.
    using Bids = std::map<Price, Level, std::greater<>>;
    using Asks = std::map<Price, Level>;

    void check(const Order& order) const;
    void rest(const Order& order, Quantity left);

    Bids bids_;
    Asks asks_;
    std::unordered_map<OrderId, Location> locations_;
};
