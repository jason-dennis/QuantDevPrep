# The story

A new strategy trades only on some days. With a window of 60 rows, we sometimes look back three months and sometimes a whole year. That is not comparable. The window should have a fixed length in the calendar, no matter how many returns are in it.

After that, we want to know when the strategy was weak, without looking at every single day.

# What to build

- `calendar_sharpe(returns, days, min_returns)` returns a `Series` with the same index as `returns`. The value of each date is the annualized Sharpe ratio of all returns in the last `days` calendar days.
- `weak_periods(ratios, limit)` returns a list of pairs `(first, last)`, one for each period in which the ratio was too low.

The parameters of `calendar_sharpe`:

- `returns`: daily returns. The index has dates (`DatetimeIndex`, without a time of day) in rising order. No date appears twice, but dates can be missing.
- `days`: the length of the window in calendar days. The window of a date contains this date and the `days - 1` calendar days before it. So with `days` 7, a window that ends on a Monday begins on the Tuesday before.
- `min_returns`: how many returns that are not missing a window needs. If it has fewer, the result is NaN.

It raises a `ValueError` if `days` is smaller than 1 or `min_returns` is smaller than 2. In this function, missing returns are ignored. If all returns in the window are equal, the result is NaN, as before.

The parameters of `weak_periods`:

- `ratios`: the result of `rolling_sharpe` or `calendar_sharpe`.
- `limit`: a ratio is too low if it is smaller than this number.

# What is a period?

- First remove all NaN values from `ratios`.
- A period is a sequence of rows, directly one after the other, in which every ratio is too low. It is as long as possible.
- `first` and `last` are the dates of its first and its last row. For a period with only one row, they are the same.
- The periods are ordered by time.

# Example

There are returns on March 2, 3 and 9:

```
returns: 0.01, 0.03, 0.02
calendar_sharpe(returns, 7, 2)
    -> nan, 22.449944, 56.124861
```

The window of March 2 has only one return, so there is no result. The window of March 9 begins on March 3, so it contains 0.03 and 0.02. Their average is 0.025 and their standard deviation is 0.0070711.

```
ratios on March 2 to 6: 1.0, -0.5, nan, -0.1, 2.0
weak_periods(ratios, 0)  -> [(March 3, March 5)]
```

The NaN on March 4 is removed first, so March 3 and March 5 are directly one after the other.

# What I will ask

- Why is it dangerous if a window contains only very few returns?
- How would you decide that a strategy has really stopped working, and is not only unlucky?
