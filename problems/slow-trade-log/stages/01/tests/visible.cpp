#include <string>

#include "test.h"
#include "trade_log.h"

TEST(ExampleFromTheDescription) {
    const Summary s = summarize("A;1.5;10\nB;7;1\nA;1.25;30\nA;x;1\n");
    CHECK_EQ(s.bad_lines, 1u);
    CHECK_EQ(s.symbols.size(), 2u);
    CHECK(s.symbols.at("A") == (Stats{2, 40, 525'000, 12'500, 15'000}));
    CHECK(s.symbols.at("B") == (Stats{1, 1, 70'000, 70'000, 70'000}));
}

TEST(AMillionLines) {
    std::string text;
    for (int i = 0; i < 1'000'000; ++i)
        text += "SYMBOL" + std::to_string(i % 500) + ";" + std::to_string(1 + i % 90) + ".25;" + std::to_string(1 + i % 7) + "\n";
    const Summary s = summarize(text);
    CHECK_EQ(s.symbols.size(), 500u);
    CHECK_EQ(s.symbols.at("SYMBOL3").trades, 2'000);
    CHECK_EQ(s.bad_lines, 0u);
}
