Now the feed also sends trades: somebody bought or sold a quantity at a price. An old quote is worthless, but an old trade still counts, because the strategy needs the total volume. So quotes are replaced as before, but trades are added up.

# What to build

Add `TradeSummary`, change `Update`, and add the method `publish_trade`:

```
struct TradeSummary {
    // sum of the quantities
    std::int64_t volume;
    // price of the newest trade
    std::int64_t last;
    // highest price
    std::int64_t high;
    // lowest price
    std::int64_t low;

    friend bool operator==(
        const TradeSummary&,
        const TradeSummary&) = default;
};

struct Update {
    SymbolId symbol;
    // empty if there was no new quote
    std::optional<Quote> quote;
    // empty if there were no new trades
    std::optional<TradeSummary> trades;
};

void publish_trade(SymbolId symbol,
                   std::int64_t price,
                   std::int64_t quantity)
```

`publish_trade` adds one trade to the summary of this symbol. The quantity is always positive.

# The rules

- A summary covers all trades of a symbol since `poll` last returned this symbol. After that, it starts again from nothing.
- A symbol still waits at most once. If it has a new quote and new trades, both come out together in one update. `pending()` counts the symbol once.
- A symbol starts to wait when its first quote or its first trade arrives, whichever comes first. Everything that arrives later does not change its place.

# Example

```
publish_trade(1, 100, 5)
publish(2, {1, 2})
publish_trade(1, 103, 2)
publish(1, {99, 101})
publish_trade(1, 99, 3)
pending()  -> 2
poll()     -> symbol 1, quote {99, 101},
              trades: volume 10, last 99,
                      high 103, low 99
poll()     -> symbol 2, quote {1, 2}, no trades
poll()     -> nullopt
```
