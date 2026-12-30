#pragma once
#include <vector>

enum class Side { Buy, Sell };

struct Result {
    int price = 0;
    int volume = 0;
    bool operator==(const Result&) const = default;
};

class Auction {
public:
    // reference: the last price of yesterday
    explicit Auction(int reference) { (void)reference; }

    // false if the id already exists
    bool add(int id, Side side, int price, int quantity) {
        (void)id;
        (void)side;
        (void)price;
        (void)quantity;
        return false;
    }

    // false if there is no such order
    bool cancel(int id) {
        (void)id;
        return false;
    }

    // The price at which the most pieces can be traded now, and how many these are
    Result indicate() const { return {}; }
};
