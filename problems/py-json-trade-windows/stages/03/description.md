# The story

Windows with fixed borders can hide something: a burst of trades around midnight is split into two days. So now we use a window that moves. At every trade, we look back a certain time and ask how much was traded.

# What to build

Two functions:

- `rolling_volume(trades, symbol, length)` returns a list of pairs `(time, volume)`. There is one pair for each different time at which this symbol was traded, ordered by time. `volume` is the sum of the quantities of all trades of this symbol in the window that ends at `time`.
- `busiest_window(trades, symbol, length)` returns the pair with the largest volume from `rolling_volume`. If several have the same volume, it is the earliest one. If the symbol was never traded, it returns `None`.

The parameters are the same for both:

- `trades`: a list of `Trade` objects of all symbols, in any order.
- `symbol`: only trades of this symbol count.
- `length`: the length of the window as a `timedelta`. Both functions raise a `ValueError` if it is 0 or negative.

# Which trades are in a window?

For a window that ends at `time`, these are all trades that are later than `time - length` and not later than `time`. So a trade that is exactly `length` old does not count any more.

All trades at exactly the same time belong to the same pair.

# The rules

- For a symbol without trades, `rolling_volume` returns an empty list.
- With 300,000 trades of one symbol, it takes less than two seconds. Do not go through the window again for every trade.

# Example

ABC was traded four times: 10 pieces at 09:00, 20 at 09:30, 5 at 10:00 and 5 more at 10:00.

```
rolling_volume(trades, "ABC", timedelta(hours=1))
    -> (09:00, 10), (09:30, 30), (10:00, 30)
busiest_window(trades, "ABC", timedelta(hours=1))
    -> (09:30, 30)
```

At 10:00, the trade from 09:00 is exactly one hour old and does not count. So the volume is 20 + 5 + 5.

# What I will ask

- How often does each trade enter and leave your window?
- What would you do if you needed the largest price in the window and not the sum?
