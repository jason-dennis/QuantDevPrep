#include "conflator.h"
#include "test.h"

TEST(SummaryStartsAgainAfterPoll) {
    Conflator c;
    c.publish_trade(1, 100, 5);
    c.publish(1, {1, 2});
    c.poll();
    c.publish_trade(1, 50, 1);
    const auto u = c.poll();
    CHECK(!u->quote.has_value());
    CHECK((u->trades == TradeSummary{1, 50, 50, 50}));
}

TEST(NoShareIsLost) {
    Conflator c;
    std::int64_t sent = 0;
    std::int64_t seen = 0;
    for (int i = 0; i < 100'000; ++i) {
        c.publish_trade(static_cast<SymbolId>(i % 37), 100, i % 7 + 1);
        sent += i % 7 + 1;
        if (i % 5 == 0) seen += c.poll()->trades->volume;
    }
    while (const auto u = c.poll()) seen += u->trades->volume;
    CHECK_EQ(seen, sent);
}
