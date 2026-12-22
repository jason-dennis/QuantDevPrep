Next, the strategy wants to know the highest and the lowest price in the window.

# What to build

Add two methods to `RollingStats`:

```
std::optional<std::int64_t> high(Millis now)
std::optional<std::int64_t> low(Millis now)
```

- `high(now)` is the highest price of all trades in the window, and `low(now)` is the lowest one. The quantities do not matter.
- Both return `nullopt` if there are no trades in the window.
- The window and the rules about time are the same as in stage 1.

# Example

```
RollingStats s(100);
s.on_trade(0, 50, 1);
s.on_trade(10, 70, 1);
s.on_trade(20, 60, 1);
s.on_trade(30, 40, 1);
s.high(50)   -> 70
s.low(50)    -> 40
// the trade at 70 is out, 60 is now the highest
s.high(110)  -> 60
// now the trade at 60 is out too
s.high(120)  -> 40
// all trades are out
s.high(130)  -> nullopt
```

# Speed

This is harder than the average. When the highest trade leaves the window, you need the next highest one, and a sum does not tell you that. Averaged over many calls, every operation should still take constant time. A single call may take longer. Searching the whole window is too slow.
