#pragma once
#include <vector>

#include "test.h"
#include "types.h"

inline std::vector<qdp::Row> trade_rows(const std::vector<Trade>& trades) {
    std::vector<qdp::Row> rows;
    for (const Trade& t : trades)
        rows.push_back({qdp::to_text(t.resting), qdp::to_text(t.incoming),
                        qdp::to_text(t.price), qdp::to_text(t.quantity)});
    return rows;
}

// CHECK_TRADES(book.submit(order), {{1, 2, 100, 10}});
#define CHECK_TRADES(actual, ...)                                              \
    qdp::check_table(QDP_HERE(actual), {"resting", "incoming", "price", "quantity"}, \
                     trade_rows(actual), trade_rows(std::vector<Trade> __VA_ARGS__))
