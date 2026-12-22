#pragma once
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "types.h"

enum class TimeInForce {
    Day,  // rest what is left
    IOC,  // immediate or cancel: drop what is left
    FOK,  // fill or kill: all of it now, or nothing
};

class OrderBook {
public:
    std::vector<Trade> submit(const Order& order, TimeInForce tif = TimeInForce::Day);
    std::vector<Trade> submit_iceberg(const Order& order, Quantity display);
    bool cancel(OrderId id);

    std::optional<Price> best(Side side) const;
    Quantity volume_at(Side side, Price price) const;

private:
    struct Resting {
        OrderId id;
        Quantity quantity;
        Quantity hidden;   // the rest of an iceberg, 0 for a normal order
        Quantity display;  // size of the next slice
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
    void rest(const Order& order, Quantity left, Quantity display);
    template <class Levels>
    static bool crosses(const Order& order, const Levels& levels, Price level);
    template <class Levels>
    std::vector<Trade> match(const Order& order, Quantity& left, Levels& levels);
    template <class Levels>
    static bool can_fill(const Order& order, const Levels& levels);

    Bids bids_;
    Asks asks_;
    std::unordered_map<OrderId, Location> locations_;
};
