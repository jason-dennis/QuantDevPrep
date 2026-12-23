#include <string>
#include <string_view>

#include "test.h"
#include "trade_log.h"

TEST(PiecesOfTheExample) {
    LogReader r;
    r.add("A;1");
    CHECK_EQ(r.summary().bad_lines, 1u);
    r.add("2;5\nB;");
    CHECK(r.summary().symbols.at("A") == (Stats{1, 5, 600'000, 120'000, 120'000}));
    CHECK_EQ(r.summary().bad_lines, 1u);
    r.add("1;1");
    CHECK_EQ(r.summary().bad_lines, 0u);
    CHECK_EQ(r.summary().symbols.size(), 2u);
}

TEST(EveryWayToDivideIt) {
    const std::string text = "A;1.5;10\n\nBC;7;1\nA;1.25;30\nA;x;1\nBC;9.99;3";
    const Summary expected = summarize(text);
    for (std::size_t i = 0; i <= text.size(); ++i)
        for (std::size_t j = i; j <= text.size(); ++j) {
            LogReader r;
            r.add(std::string_view(text).substr(0, i));
            r.add(std::string_view(text).substr(i, j - i));
            r.add(std::string_view(text).substr(j));
            CHECK(r.summary() == expected);
        }
}
