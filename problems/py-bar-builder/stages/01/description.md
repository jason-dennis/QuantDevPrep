# The story

A share is traded thousands of times per minute. Nobody can look at so many numbers, so we put all trades of a period together into one bar. It says how the price began, how high and how low it went, how it ended, and how many pieces were traded.

# What to build

- `time_bars(trades, length)` returns a DataFrame with one row for each period in which there was at least one trade.

`trades` is a DataFrame with the columns `time` (timestamps), `price` and `size` (number of pieces). It can have more columns. `length` is a `pd.Timedelta`, the length of a period. It always divides a day into equal parts, such as 5 minutes or 1 hour.

# The periods

- The first period of a day begins at midnight. The others follow without a gap.
- The beginning belongs to a period, and the end belongs to the next one. With 5 minutes, a trade at exactly 09:05:00 belongs to the bar of 09:05.

# The columns of the result

- `open`: the price of the first trade in this period.
- `high` and `low`: the highest and the lowest price.
- `close`: the price of the last trade.
- `volume`: the sum of all sizes.

The index is the beginning of the period. It has the name `start` and rises.

# The rules

- `trades` is not always sorted by time. If several trades have the same time, the one that comes first in the table was first.
- `trades` does not change.
- If there are no trades, the result has no rows, but the same columns.
- 1,000,000 trades take less than a few seconds.

# Example

`length` is 5 minutes.

```
time       price   size
09:01:00    10.0    100
09:05:00    10.4     50
09:03:00    10.3    200
09:04:59     9.9    100

start    open   high   low   close   volume
09:00    10.0   10.3   9.9     9.9      400
09:05    10.4   10.4  10.4    10.4       50
```

# What I will ask

Can you make bars of 1 hour out of bars of 5 minutes? How? And the average price?
