The VWAP is the average price weighted by quantity: the sum of price * quantity, divided by the sum of the quantities.

# What I need

- `RollingStats(window)` with the length of the window in milliseconds. A window that is not positive throws `std::invalid_argument`.
- `on_trade(time, price, quantity)` adds a trade. Prices are in ticks, and quantities are positive.
- `vwap(now)` and `volume(now)` use only the trades inside the window. A trade at time `t` is inside if `now - window < t`. So a trade is out exactly `window` milliseconds after it happened.
- Without trades in the window, `vwap` is `nullopt` and `volume` is 0.

# You may assume

- Times never go backwards, over trades and questions together.
- Several trades can have the same time.
- The sum of price * quantity in one window fits into 64 bits.

# Example

```
RollingStats s(1000);
s.on_trade(0, 100, 10);  s.on_trade(500, 110, 30);
s.vwap(999)   -> 107.5
s.vwap(1000)  -> 110
s.vwap(1500)  -> nullopt
```

There can be a million trades in the window. A question must not look at all of them.
