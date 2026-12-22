#include <random>
#include <vector>

#include "bench.h"
#include "order_book.h"

BENCH("1,000,000 operations: 55% submit near the best price, 45% cancel") {
    struct Step {
        bool cancel;
        Order order;
    };
    std::mt19937 rng(7);
    std::vector<Step> steps;
    OrderId next = 1;
    for (int i = 0; i < 1'000'000; ++i) {
        const bool cancel = rng() % 100 < 45 && next > 1000;
        if (cancel) {
            steps.push_back({true, {next - 1 - rng() % 1000, Side::Buy, 0, 0}});
            continue;
        }
        const bool buy = rng() % 2 == 0;
        const Price away = static_cast<Price>(rng() % 20) - 1;
        steps.push_back({false,
                         {next++, buy ? Side::Buy : Side::Sell, buy ? 1000 - away : 1001 + away,
                          1 + static_cast<Quantity>(rng() % 100)}});
    }
    OrderBook book;
    bench.run(steps.size(), [&](std::size_t i) {
        if (steps[i].cancel) qdp::keep(book.cancel(steps[i].order.id));
        else qdp::keep(book.submit(steps[i].order));
    });
}
