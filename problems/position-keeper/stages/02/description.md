# The story

The trader still has 50 shares, and their price moves all the time. If they sold them now, how much would they win? And on the wall, there is a large screen with one number: the profit of all symbols together. It has to be right after every change of a price, and there are thousands of changes per second.

# What to build

- `void set_price(symbol, price)` sets the current price of a symbol, in cents. It is never negative.
- `std::int64_t unrealized(symbol) const` returns the profit that we would get if we closed the whole position at the current price. It is 0 for a symbol without a position, and also for a symbol that never got a price from `set_price`.
- `std::int64_t total() const` returns the sum of `realized` and `unrealized` over all symbols.

# The rules

- The price of a trade does not change the current price. Only `set_price` does that.
- `set_price` can be called before the first trade of a symbol.
- For a position in pieces, the unrealized profit is the sum over all open pieces: the current price minus their old price if they were bought, and the old price minus the current price if they were sold first.
- `set_price`, `unrealized` and `total` take constant time. They must not go through the open trades of the symbol, and `total` must not go through all symbols.

# Example

```
trade("X", 10, 100)
trade("X", 10, 110)
unrealized("X")       -> 0      // no price yet
set_price("X", 120)
unrealized("X")       -> 300    // 10 * 20 + 10 * 10
trade("X", -15, 120)
realized("X")         -> 250    // 10 * 20 + 5 * 10
unrealized("X")       -> 50
trade("Y", -5, 80)
set_price("Y", 90)
unrealized("Y")       -> -50
total()               -> 250
```

# What I will ask

- How do you make sure that `total` is never forgotten when somebody adds a new method?
- Many threads call `set_price`, and one thread reads `total`. What do you do?
