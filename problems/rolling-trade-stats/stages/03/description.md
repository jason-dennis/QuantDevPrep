One wrong trade at a crazy price moves the average a lot. The median hardly moves, so the strategy wants that too.

# What to build

Add one method to `RollingStats`:

```
std::optional<double> median(Millis now)
```

Sort all trades in the window by price. The median is the price in the middle.

- Every trade counts once, whatever its quantity. If two trades have the same price, both count.
- With an odd number of trades, there is one price in the middle.
- With an even number of trades, there are two. The median is their average, and it can end in .5.
- Without trades in the window, it is `nullopt`.

The window and the rules about time are the same as in stage 1.

# Example

```
RollingStats s(100);
s.on_trade(0, 10, 1);
s.median(0)    -> 10
s.on_trade(1, 1000, 500);
// between 10 and 1000; the 500 does not matter
s.median(1)    -> 505
s.on_trade(2, 11, 1);
// sorted: 10, 11, 1000
s.median(2)    -> 11
// the trade at time 0 is out: 11 and 1000 are left
s.median(100)  -> 505.5
s.median(102)  -> nullopt
```

# Speed

Constant time is not realistic here. A time that grows with the logarithm of the number of trades is fine. Sorting the whole window for every question is too slow.
