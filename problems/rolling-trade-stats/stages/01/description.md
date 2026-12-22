Write the class `RollingStats`. It receives every trade of one instrument and answers questions about the most recent ones, for example about the last five minutes. This time span is called the window. It moves forward with the time.

The first question is the average price. Large trades should count more, so we use the VWAP, the volume-weighted average price: the sum of price * quantity over all trades, divided by the sum of the quantities.

# What to build

- `RollingStats(window)` gets the length of the window in milliseconds. It throws `std::invalid_argument` if the length is not positive.
- `on_trade(time, price, quantity)` adds one trade. `time` is when it happened, in milliseconds. `price` is a whole number of ticks and can be 0 or negative. `quantity` is always positive.
- `vwap(now)` is the VWAP of all trades in the window. `now` is the current time in milliseconds. It returns `nullopt` if there are no trades in the window.
- `volume(now)` is the sum of the quantities of all trades in the window, or 0 if there are none.

# Which trades are in the window?

A trade at time `t` is in the window as long as `now < t + window`. So with a window of 1000, a trade at time 0 still counts at 999 and does not count at 1000.

# You may assume

- Times never go backwards. This holds for all calls together: neither `on_trade` nor a question ever gets a time that is smaller than an earlier one.
- Several trades can have the same time. All of them count.
- The sum of price * quantity in one window fits into a `std::int64_t`.

# Example

```
RollingStats s(1000);
s.on_trade(0, 100, 10);
s.on_trade(500, 110, 30);
// (100 * 10 + 110 * 30) / (10 + 30)
s.vwap(999)     -> 107.5
s.volume(999)   -> 40
// the first trade is out
s.vwap(1000)    -> 110
// the second one is out too
s.vwap(1500)    -> nullopt
s.volume(1500)  -> 0
```

# Speed and precision

- There can be a million trades in the window, and questions come after every trade. So a question must not look at all of them.
- The result must still be exact after millions of trades.
