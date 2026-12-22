#include "conflator.h"
#include "test.h"

TEST(NothingIsWaitingAtFirst) {
    Conflator c;
    CHECK(!c.poll().has_value());
    CHECK_EQ(c.pending(), 0u);
}

TEST(TheSameQuoteAgainIsStillAnUpdate) {
    Conflator c;
    c.publish(5, {1, 2});
    c.poll();
    c.publish(5, {1, 2});
    CHECK(c.poll().has_value());
}

TEST(SlowConsumerSeesEverySymbolOnce) {
    Conflator c;
    for (std::int64_t i = 0; i < 1'000'000; ++i)
        c.publish(static_cast<SymbolId>(i % 1000), {i, i + 1});
    CHECK_EQ(c.pending(), 1000u);
    for (std::int64_t i = 0; i < 1000; ++i) {
        const auto u = c.poll();
        CHECK_EQ(u->symbol, static_cast<SymbolId>(i));
        CHECK((u->quote == Quote{999'000 + i, 999'001 + i}));
    }
    CHECK(!c.poll().has_value());
}
