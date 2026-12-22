#include <string>
#include <vector>

#include "bench.h"
#include "trade_archive.h"

BENCH("1,000,000 times volume, 100,000 trades of 50 symbols") {
    std::vector<Trade> trades;
    std::vector<std::string> symbols;
    for (int i = 0; i < 50; ++i) symbols.push_back("S" + std::to_string(i));
    for (int i = 0; i < 100'000; ++i) trades.push_back({symbols[static_cast<std::size_t>(i % 50)], i, 100, 1});
    TradeArchive archive(trades);
    bench.run(1'000'000, [&](std::size_t i) {
        const auto from = static_cast<std::int64_t>(i % 50'000);
        qdp::keep(archive.volume(symbols[i % 50], from, from + 20'000));
    });
}
