Write the class `Conflator`. It stands between a fast producer, the market data feed, and a slower consumer, a trading strategy.

The feed sends a new quote whenever the price of a symbol changes. A quote has two prices: `bid`, the best price somebody pays, and `ask`, the best price somebody sells for. If the strategy is too slow, old quotes are worthless. So for every symbol, only the newest quote is kept.

In this stage, everything happens on one thread.

# What to build

- `publish(symbol, quote)` is called by the feed. It stores this quote as the newest one of the symbol. If an older quote of this symbol is still waiting, the new one replaces it.
- `poll()` is called by the strategy when it has time. It removes one waiting update and returns it: the symbol and its newest quote. It returns `nullopt` if nothing is waiting.
- `pending()` is the number of symbols that are waiting.

A symbol is waiting if it has a quote that `poll` has not returned yet. Every symbol waits at most once.

# In which order?

- `poll` returns the symbol that has been waiting longest.
- A symbol starts to wait when its first quote arrives. A newer quote replaces the old one, but the symbol keeps its place. Otherwise, a very active symbol would move back again and again and never get its turn.
- After `poll` has returned a symbol, it is not waiting any more. Its next quote puts it at the end of the queue.
- A quote with the same prices as before is still a new update.

# Example

```
publish(1, {10, 11})
publish(2, {20, 21})
// replaces {10, 11}; symbol 1 stays first
publish(1, {12, 13})
pending()  -> 2
poll()     -> symbol 1, {12, 13}
poll()     -> symbol 2, {20, 21}
poll()     -> nullopt
```

# Speed

Every operation should take constant time on average, however many quotes were published.
