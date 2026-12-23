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
    explicit OrderGate(Limits limits) { (void)limits; }

    Verdict check(const Order& order) {
        (void)order;
        return Verdict::BadOrder;
    }
};
