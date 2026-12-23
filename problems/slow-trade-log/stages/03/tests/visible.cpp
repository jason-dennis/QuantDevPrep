#include <string>

#include "test.h"
#include "trade_log.h"

TEST(TwoThreads) {
    const std::string text = "A;1;1\nB;2;2\nA;3;3\n";
    CHECK(summarize_parallel(text, 2) == summarize(text));
    CHECK(summarize_parallel(text, 2).symbols.at("A") == (Stats{2, 4, 100'000, 10'000, 30'000}));
}

TEST(EveryNumberOfThreads) {
    for (const char* text : {"", "\n", "\n\n\n", "A;1;1", "A;1;1\n", "A;1;1\n\n", "x\nA;1;1\nBBBBBBBBBBBBBBBBBBBBBBBBBBBB;2;3\ny"})
        for (std::size_t threads = 1; threads <= 12; ++threads)
            CHECK(summarize_parallel(text, threads) == summarize(text));
}
