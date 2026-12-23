#include <random>
#include <string>
#include <string_view>

#include "test.h"
#include "trade_log.h"

TEST(VeryLongLines) {
    const std::string longest(996, 'x'), too_long(997, 'x');
    CHECK_EQ(summarize(longest + ";1;1").symbols.size(), 1u);
    CHECK_EQ(summarize(too_long + ";1;1").bad_lines, 1u);
    CHECK_EQ(summarize(too_long + ";1;1\nA;1;1\n").symbols.size(), 1u);
    for (const std::string& symbol : {longest, too_long}) {
        const std::string text = symbol + ";1;1\nA;1;1\n" + symbol + ";1;1\n";
        LogReader r;
        for (const char c : text) r.add(std::string_view(&c, 1));
        CHECK(r.summary() == summarize(text));
        CHECK_EQ(r.summary().bad_lines, symbol.size() == 996 ? 0u : 2u);
    }
}

TEST(RandomPieces) {
    std::mt19937 random(7);
    std::string text;
    for (int i = 0; i < 3'000; ++i) {
        text += "S" + std::to_string(random() % 20) + ";" + std::to_string(random() % 30);
        if (random() % 2) text += "." + std::to_string(random() % 2'000);
        text += random() % 20 ? ";" : "";
        text += std::to_string(random() % 50) + "\n";
    }
    const Summary expected = summarize(text);
    for (int round = 0; round < 40; ++round) {
        LogReader r;
        for (std::size_t i = 0; i < text.size();) {
            // The memory of the piece does not exist any more after the call.
            const std::string piece = text.substr(i, random() % (round < 20 ? 5 : 200));
            r.add(piece);
            i += piece.size();
        }
        CHECK(r.summary() == expected);
    }
}

TEST(OneCharacterAtATime) {
    LogReader r;
    const std::string line = "SYMBOL;12.5;100\n";
    for (int i = 0; i < 100'000; ++i)
        for (const char& c : line) r.add(std::string_view(&c, 1));
    CHECK_EQ(r.summary().symbols.at("SYMBOL").trades, 100'000);
    CHECK_EQ(LogReader().summary().bad_lines, 0u);
}

TEST(ALineWithoutAnEnd) {
    LogReader r;
    const std::string piece(1'000'000, 'x');
    for (int i = 0; i < 2'000; ++i) r.add(piece.substr(0, 1'000));
    for (int i = 0; i < 200; ++i) r.add(piece);
    CHECK_EQ(r.summary().bad_lines, 1u);
    r.add("\nA;1;1");
    CHECK_EQ(r.summary().bad_lines, 1u);
    CHECK_EQ(r.summary().symbols.size(), 1u);
}
