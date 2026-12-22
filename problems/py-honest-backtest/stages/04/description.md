# The story

A colleague shows you a strategy with a Sharpe ratio of 9. You are sure that it uses the future somewhere, but the code has 400 lines. There is a simple way to test it without reading the code: hide the future and see whether the signals of the past change. An honest strategy cannot notice the difference.

# What to build

- `looks_ahead(strategy, prices)` returns `True` if the strategy uses future prices, and `False` if it is honest.

The parameters:

- `strategy`: a function. It gets a `Series` of prices and returns a `Series` of signals with the same length.
- `prices`: a `Series` of prices, at least one. The tests use up to 300 of them.

# When is a strategy honest?

- Call the strategy with all prices. This gives you a signal for each day.
- Then, for every number of days from 1 up to all of them, call it with only the first prices, as if the later ones did not exist yet.
- The strategy is honest if the signals for these first days are always the same as in the first call. A difference of up to 1e-9 is a rounding error and is fine. NaN and NaN are the same.
- If there is any other difference on any day, the strategy uses the future.

# The rules

- The strategy may change the `Series` that it gets. This must not change `prices` and must not disturb your test. So give it a copy every time.
- The strategy always returns the same result for the same prices.

# Example

```
def honest(prices):
    return (prices > prices.shift(1)).astype(float)

def cheat(prices):
    return (prices > prices.mean()).astype(float)

looks_ahead(honest, prices)  -> False
looks_ahead(cheat, prices)   -> True
```

`cheat` looks harmless, but the mean contains all prices, also the ones that come later. On the first day, nobody can know it.

# What I will ask

- Why is it not enough to remove only the last price?
- Which kinds of look-ahead does this test not find?
