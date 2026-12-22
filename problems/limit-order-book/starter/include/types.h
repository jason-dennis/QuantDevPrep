#pragma once
#include <cstdint>

using OrderId = std::uint64_t;
using Price = std::int64_t;     // in ticks
using Quantity = std::int64_t;

enum class Side { Buy, Sell };

struct Order {
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;
};

struct Trade {
    OrderId resting;   // the order that was already in the book
    OrderId incoming;  // the order that caused the trade
    Price price;
    Quantity quantity;

    friend bool operator==(const Trade&, const Trade&) = default;
};
