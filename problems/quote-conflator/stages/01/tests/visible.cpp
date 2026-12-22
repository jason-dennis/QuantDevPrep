#include "conflator.h"
#include "test.h"

TEST(NewestQuoteInTheOldPlace) {
    Conflator c;
    c.publish(1, {10, 11});
    c.publish(2, {20, 21});
    c.publish(1, {12, 13});
    CHECK_EQ(c.pending(), 2u);
    const auto first = c.poll();
    CHECK(first.has_value());
    CHECK_EQ(first->symbol, 1u);
    CHECK((first->quote == Quote{12, 13}));
    CHECK_EQ(c.poll()->symbol, 2u);
    CHECK(!c.poll().has_value());
}

TEST(AfterPollTheSymbolStartsAgain) {
    Conflator c;
    c.publish(1, {10, 11});
    c.publish(2, {20, 21});
    c.poll();
    c.publish(1, {14, 15});
    CHECK_EQ(c.poll()->symbol, 2u);
    const auto again = c.poll();
    CHECK_EQ(again->symbol, 1u);
    CHECK((again->quote == Quote{14, 15}));
}
