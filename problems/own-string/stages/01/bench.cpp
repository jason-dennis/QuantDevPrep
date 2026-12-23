#include <vector>

#include "bench.h"
#include "own_string.h"

BENCH("5,000,000 times: copy a text with 10 characters") {
    const std::vector<String> names{"MSFT.O.USD", "AAPL.O.USD", "NVDA.O.USD", "GOOG.O.USD"};
    bench.run(5'000'000, 256, [&](std::size_t i) {
        const String copy = names[i % 4];
        qdp::keep(copy);
    });
}
