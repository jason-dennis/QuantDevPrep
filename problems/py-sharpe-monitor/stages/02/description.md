# The story

One number for ten years hides a lot. Maybe the strategy was great in the beginning and has stopped working. So we calculate the ratio again for every day, but only with the most recent returns.

# What to build

- `rolling_sharpe(returns, window)` returns a `Series` with the same index as `returns`. The value of each row is the annualized Sharpe ratio of the last `window` rows. The row itself is the last one of them.

The parameters:

- `returns`: daily returns as in stage 1.
- `window`: the number of rows in a window. It raises a `ValueError` if this is smaller than 2.

The calculation is the same as in stage 1, with a risk-free return of 0.

# When is there no result?

The value of a row is NaN if

- there are fewer than `window` rows up to this one,
- a return in the window is missing, or
- all returns in the window are equal.

# The rules

- `returns` does not change.
- 1,000,000 rows with a window of 252 take about a second. So do not call `sharpe_ratio` for every row.

# Example

```
rolling_sharpe(pd.Series([0.01, 0.03, 0.01, 0.01]), 2)
    -> nan, 22.449944, 22.449944, nan
```

In the last window, both returns are 0.01.

# What I will ask

- A window of 60 days needs 60 days before the first result. What could you show before that?
- One extreme return enters the window today. When does it disappear, and what does the curve look like at that moment?
