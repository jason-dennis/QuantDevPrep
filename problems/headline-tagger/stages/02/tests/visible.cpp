#include <string>
#include <vector>

#include "headline_tagger.h"
#include "test.h"

using Tickers = std::vector<std::string>;

TEST(RealHeadlines) {
    HeadlineTagger tagger;
    tagger.add("AT&T", "T");
    tagger.add("Acme", "ACME");
    tagger.add("Global", "GLB");
    CHECK_EQ(tagger.tags("ACME's deal with at&t: Acme wins"), (Tickers{"ACME", "T"}));
    CHECK_EQ(tagger.tags("Acme, Global: \"no deal\""), (Tickers{"ACME", "GLB"}));
}

TEST(OneTickerForTwoNames) {
    HeadlineTagger tagger;
    tagger.add("Acme", "ACME");
    tagger.add("Acme Rockets", "ACME");
    CHECK_EQ(tagger.tags("Acme Rockets fly"), (Tickers{"ACME"}));
}
