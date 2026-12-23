#include <string>

#include "bench.h"
#include "trade_log.h"

BENCH("300 times a log with 10,000 lines") {
    std::string text;
    for (int i = 0; i < 10'000; ++i)
        text += "SYM" + std::to_string(i * 7 % 300) + ";" + std::to_string(1 + i % 900) + ".25;" + std::to_string(1 + i % 700) + "\n";
    bench.run(300, 1, [&](std::size_t) { qdp::keep(summarize(text)); });
}
