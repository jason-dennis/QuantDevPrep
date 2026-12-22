#pragma once
#include <cstdint>

using OrderId = std::uint64_t;
using Price = std::int64_t;     // in ticks, can be negative
using Quantity = std::int64_t;  // number of shares

enum class Side { Buy, Sell };

struct Order {
    OrderId id;         // chosen by the sender
    Side side;
    Price price;        // the limit: a buyer pays at most, a seller wants at least this
    Quantity quantity;
};

struct Trade {
    OrderId resting;   // the order that was already in the book
    OrderId incoming;  // the order that caused the trade
    Price price;
    Quantity quantity;

    friend bool operator==(const Trade&, const Trade&) = default;
};
