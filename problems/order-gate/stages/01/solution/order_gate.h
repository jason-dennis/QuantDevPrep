#pragma once
#include <cstdint>
#include <string>

enum class Side { Buy, Sell };

enum class Verdict { Ok, BadOrder, TooLarge, TooExpensive };

struct Order {
    std::uint64_t id;
    std::string symbol;
    Side side;
    std::int64_t quantity;
    std::int64_t price;
};

struct Limits {
    std::int64_t max_quantity;
    std::int64_t max_value;
};

class OrderGate {
public:
    explicit OrderGate(Limits limits) : limits_(limits) {}

    Verdict check(const Order& order) {
        if (order.quantity <= 0 || order.price <= 0) return Verdict::BadOrder;
        if (order.quantity > limits_.max_quantity) return Verdict::TooLarge;
        // Divided and not multiplied, because the product can be too large for 64 bits.
        if (order.quantity > limits_.max_value / order.price) return Verdict::TooExpensive;
        return Verdict::Ok;
    }

private:
    Limits limits_;
};
