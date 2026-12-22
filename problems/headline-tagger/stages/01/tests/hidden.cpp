#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(NamesWithTheSameBeginning) {
    HeadlineTagger tagger;
    tagger.add("North Bank of Trade", "NBT");
    tagger.add("North", "N");
    tagger.add("North Bank", "NB");
    CHECK_EQ(tagger.tags("North Bank of Trade"), (Tickers{"N", "NB", "NBT"}));
    CHECK_EQ(tagger.tags("North Bank of"), (Tickers{"N", "NB"}));
    CHECK_EQ(tagger.tags("the North North Bank"), (Tickers{"N", "N", "NB"}));
}

TEST(ABeginningIsNotAName) {
    HeadlineTagger tagger;
    tagger.add("a b c", "ABC");
    CHECK(tagger.tags("a b").empty());
    CHECK(tagger.tags("a b x c").empty());
    CHECK(tagger.tags("b c").empty());
    CHECK_EQ(tagger.tags("a a b c"), (Tickers{"ABC"}));
    CHECK(tagger.tags("A B C").empty());
}

TEST(ManyCompanies) {
    HeadlineTagger tagger;
    for (int i = 0; i < 100'000; ++i)
        tagger.add("Company " + std::to_string(i) + " Holding", "T" + std::to_string(i));
    for (int i = 0; i < 100'000; ++i) {
        const std::string number = std::to_string(i);
        CHECK_EQ(tagger.tags("Shares of Company " + number + " Holding rise"), (Tickers{"T" + number}));
    }
}
