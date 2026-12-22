#include "conflator.h"
#include "test.h"

TEST(TradesAreAddedUp) {
    Conflator c;
    c.publish_trade(1, 100, 5);
    c.publish_trade(1, 103, 2);
    c.publish_trade(1, 99, 3);
    const auto u = c.poll();
    CHECK(!u->quote.has_value());
    CHECK((u->trades == TradeSummary{10, 99, 103, 99}));
    CHECK(!c.poll().has_value());
}

TEST(QuoteAndTradesComeTogether) {
    Conflator c;
    c.publish_trade(1, 100, 5);
    c.publish(2, {1, 2});
    c.publish(1, {99, 101});
    CHECK_EQ(c.pending(), 2u);
    const auto u = c.poll();
    CHECK_EQ(u->symbol, 1u);
    CHECK((u->quote == Quote{99, 101}));
    CHECK_EQ(u->trades->volume, 5);
    CHECK(!c.poll()->trades.has_value());
}
