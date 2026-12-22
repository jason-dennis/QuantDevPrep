#include "order_book.h"

std::vector<Trade> OrderBook::submit(const Order& order) {
    (void)order;
    return {};
}

bool OrderBook::cancel(OrderId id) {
    (void)id;
    return false;
}

std::optional<Price> OrderBook::best(Side side) const {
    (void)side;
    return std::nullopt;
}

Quantity OrderBook::volume_at(Side side, Price price) const {
    (void)side;
    (void)price;
    return 0;
}
