#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(ExampleFromTheDescription) {
    HeadlineTagger tagger;
    tagger.add("Global", "GLB");
    tagger.add("Big Global Company", "BGC");
    tagger.add("Company Store", "CPS");
    CHECK_EQ(tagger.tags("Big Global Company Store opens"), (Tickers{"BGC", "GLB", "CPS"}));
    CHECK_EQ(tagger.tags("Big Global"), (Tickers{"GLB"}));
    CHECK(tagger.tags("Globalization").empty());
    CHECK(tagger.tags("").empty());
}

TEST(NewTicker) {
    HeadlineTagger tagger;
    tagger.add("Acme", "ACM");
    tagger.add("Acme", "ACME");
    CHECK_EQ(tagger.tags("buy Acme"), (Tickers{"ACME"}));
}
