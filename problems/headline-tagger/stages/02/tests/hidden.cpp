#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(Apostrophes) {
    HeadlineTagger tagger;
    tagger.add("Levi's Jeans", "LEVI");
    tagger.add("O'Shea", "OSH");
    tagger.add("s", "SSS");
    CHECK_EQ(tagger.tags("LEVI JEANS"), (Tickers{"LEVI"}));
    CHECK_EQ(tagger.tags("levi'S jeans"), (Tickers{"LEVI"}));
    CHECK_EQ(tagger.tags("o shea"), (Tickers{"OSH"}));
    CHECK_EQ(tagger.tags("O'SHEA's"), (Tickers{"OSH"}));
    CHECK(tagger.tags("Acme's").empty());
    CHECK(tagger.tags("Acme'sun").empty());
    CHECK_EQ(tagger.tags("the 's"), (Tickers{"SSS"}));
    CHECK(tagger.tags("Acme'").empty());
    CHECK_EQ(tagger.tags("Acme's's"), (Tickers{"SSS"}));
}

TEST(NamesWithoutWords) {
    HeadlineTagger tagger;
    tagger.add("", "A");
    tagger.add("?!", "B");
    CHECK(tagger.tags("?! what").empty());
}

TEST(OtherCharacters) {
    HeadlineTagger tagger;
    tagger.add("Caf\xc3\xa9 Nord", "CAF");
    tagger.add("3M", "MMM");
    CHECK_EQ(tagger.tags("caf\xc3\xa9\tNORD\xff"), (Tickers{"CAF"}));
    CHECK_EQ(tagger.tags("  --3m--  "), (Tickers{"MMM"}));
    CHECK(tagger.tags("33M").empty());
}

TEST(OrderOfTheFirstPositions) {
    HeadlineTagger tagger;
    tagger.add("b", "X");
    tagger.add("a", "Y");
    tagger.add("c", "X");
    CHECK_EQ(tagger.tags("c a b a"), (Tickers{"X", "Y"}));
}
