# The story

A nice idea is not enough. We take the prices of a whole day and look: after strong pressure from the buyers, did the price really rise? For that, we compare each moment with the price a little later.

# What to build

- `pressure_report(prices, wait, groups=5)` returns a DataFrame. `prices` is a result of `best_prices`, `wait` is a `pd.Timedelta` of at least 0, and `groups` is a whole number of at least 1. Otherwise, raise `ValueError` for `groups`.

# How it works

- Leave out all rows in which `middle` or `pressure` is NaN.
- If several of the remaining rows have the same time, keep only the last one.
- For each row at the time t, find the row that was valid at t + `wait`. This is the last one whose time is not later than t + `wait`. The change is the `middle` of that row minus the `middle` of this row.
- If t + `wait` is later than the last row, we do not know the future. Leave out this row.
- Put each row into a group by its pressure. The range from -1 to 1 is divided into `groups` equal parts with the numbers 0, 1, 2 and so on. The lower border belongs to a group, the upper border belongs to the next one. Only 1 itself belongs to the last group.

If a pressure is not more than 1e-9 below a border, it counts as on the border, because floats are not exact.

# The result

One row for each group, also for empty ones. The index has the name `group` and contains the numbers. The columns are:

- `count`: the number of rows in this group.
- `mean_change`: the average change.
- `up`: the share of rows with a change larger than 0, between 0 and 1.
- `down`: the share of rows with a change smaller than 0.

For a group without rows, `count` is 0, and the others are NaN.

# Example

`wait` is 10 seconds, and `groups` is 2.

```
time       middle   pressure
09:00:00    10.0       0.5
09:00:05    10.1      -0.2
09:00:12    10.3       0.0
09:00:20    10.2       0.9

group   count   mean_change    up   down
  0       1         0.2       1.0    0.0
  1       1         0.1       1.0    0.0
```

At 09:00:00 + 10 seconds, the row of 09:00:05 is still valid. At 09:00:15, it is the one of 09:00:12. For the last two rows, the future is unknown.

# What I will ask

- The report shows a clear connection. Which costs and delays decide whether you can earn money with it?
- Two neighboring rows see almost the same future. Why is `count` too optimistic as a measure of how sure we are?
