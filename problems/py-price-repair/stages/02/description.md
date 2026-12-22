# The story

The next step looks simple: how much did each price change from one day to the next? But the gaps are a problem. If you fill them with the old price, you get a return of 0 on days when nothing was known, and the share looks safer than it is. If you ignore every return next to a gap, you lose a lot of data.

# What to build

- `daily_returns(table, max_gap=0)` returns a DataFrame with the same index and columns as `table`. Each value is a return, for example 0.02 for a rise of 2 %.

The parameters:

- `table`: the result of `to_table`. Every row is a weekday, and missing prices are NaN.
- `max_gap`: the largest number of missing days in a row that we accept. It raises a `ValueError` if this is negative.

# How a return is calculated

For a day with a price:

- Find the last price of the same symbol before this day. All days between them are missing.
- If there is no price before, the result is NaN.
- If more than `max_gap` days are missing between them, the result is NaN.
- Otherwise, the result is today's price / last price - 1.

For a day without a price, the result is always NaN. It is never 0.

# The rules

- `table` does not change.
- The result for a day depends only on this day and on days before it.

# Example

```
price   100    nan    nan    110    121

max_gap 0      nan  nan  nan  nan   0.1
max_gap 1      nan  nan  nan  nan   0.1
max_gap 2      nan  nan  nan  0.1   0.1
```

Between 100 and 110, two days are missing.

# What I will ask

- The return over a gap covers several days, but it is in the row of one day. Which statistics does this disturb?
- `DataFrame.pct_change` seems to do the same. What does it do with gaps?
