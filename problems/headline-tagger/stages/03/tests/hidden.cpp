#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(GoBackToTheLastName) {
    HeadlineTagger tagger;
    tagger.add("a", "A");
    tagger.add("a b c d", "ABCD");
    tagger.add("b c", "BC");
    CHECK_EQ(tagger.main_tags("a b c e"), (Tickers{"A", "BC"}));
    CHECK_EQ(tagger.main_tags("a b c d b c"), (Tickers{"ABCD", "BC"}));
    CHECK_EQ(tagger.main_tags("a a a"), (Tickers{"A"}));
    CHECK(tagger.main_tags("").empty());
}

TEST(RemoveTheLongName) {
    HeadlineTagger tagger;
    tagger.add("a b", "AB");
    tagger.add("a b c d", "ABCD");
    tagger.add("a x", "AX");
    CHECK(!tagger.remove("a b c"));
    CHECK(!tagger.remove("a"));
    CHECK(!tagger.remove(""));
    CHECK(tagger.remove("a b c d"));
    CHECK_EQ(tagger.tags("a b c d a x"), (Tickers{"AB", "AX"}));
    tagger.add("a b c", "ABC");
    CHECK_EQ(tagger.main_tags("a b c d"), (Tickers{"ABC"}));
}

TEST(AddAndRemoveForYears) {
    HeadlineTagger tagger;
    tagger.add("Company", "C");
    for (int i = 0; i < 200'000; ++i) {
        const std::string name = "Company " + std::to_string(i) + " Holding";
        tagger.add(name, "X");
        CHECK(tagger.remove(name));
    }
    CHECK_EQ(tagger.tags("Company 7 Holding"), (Tickers{"C"}));
}
