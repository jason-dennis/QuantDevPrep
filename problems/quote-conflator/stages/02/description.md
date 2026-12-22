Now the feed also sends trades. An old quote is worthless, but an old trade still counts: the strategy needs the total volume. So trades are added up instead of replaced.

# What I need

```
struct TradeSummary {
    std::int64_t volume;  // sum of the quantities
    std::int64_t last;    // newest price
    std::int64_t high;
    std::int64_t low;

    friend bool operator==(const TradeSummary&, const TradeSummary&) = default;
};

struct Update {
    SymbolId symbol;
    std::optional<Quote> quote;          // set if there was a new quote
    std::optional<TradeSummary> trades;  // set if there were new trades
};

void publish_trade(SymbolId symbol, std::int64_t price, std::int64_t quantity)
```

- A symbol waits at most once. Its quote and its trades come out together in one update.
- The place in the queue is decided by whatever arrived first, a quote or a trade.
- After `poll`, the summary of this symbol starts again from nothing.
