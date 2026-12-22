#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(LongestNames) {
    HeadlineTagger tagger;
    tagger.add("Global", "GLB");
    tagger.add("Big Global Company", "BGC");
    tagger.add("Company Store", "CPS");
    CHECK_EQ(tagger.main_tags("Big Global Company Store"), (Tickers{"BGC"}));
    CHECK_EQ(tagger.main_tags("Global Company Store"), (Tickers{"GLB", "CPS"}));
    CHECK_EQ(tagger.main_tags("Big Global deal"), (Tickers{"GLB"}));
}

TEST(RemoveNames) {
    HeadlineTagger tagger;
    tagger.add("North Bank", "NB");
    tagger.add("North", "N");
    CHECK(!tagger.remove("North Bank of"));
    CHECK(!tagger.remove("Bank"));
    CHECK(tagger.remove("NORTH"));
    CHECK(!tagger.remove("North"));
    CHECK_EQ(tagger.tags("North Bank"), (Tickers{"NB"}));
    CHECK(tagger.remove("north bank"));
    CHECK(tagger.tags("North Bank").empty());
}
