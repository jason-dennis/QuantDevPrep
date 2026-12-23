# The story

The relation changes slowly over the years. So we do not use one line for everything. For each day, we use the line of the days before it. If today's price is far away from this line, something unusual has happened.

The most frequent mistake in such research is to look into the future: today's price must not be a part of the line that judges it.

# What to build

- `z_scores(x, y, window)` returns a Series with one number for each date on which both have a price, in the order of the dates. `window` is the number of days for the line, at least 3.

For each such day:

- Take the `window` days directly before it. Only dates on which both have a price are counted. The day itself does not belong to them.
- Find alpha and beta for these days as in stage 1.
- The error of a day is y - alpha - beta * x. The standard deviation of the errors is the square root of the sum of all squared errors divided by `window - 2`.
- The z-score is today's error divided by this standard deviation.

# When is the result NaN?

- For the first `window` days, because there are not enough days before them.
- If `x` has the same price on all days of the window.
- If the standard deviation is practically 0, because all days are exactly on a line. "Practically" means at most 1e-9 times the mean of y in the window, or at most 1e-9 if this mean is smaller than 1.

# The rules

- If you change a price, the results of earlier days must not change.
- 20,000 days with a window of 100 take less than about a second. A loop over all days that calls pandas each time is too slow.

# Example

`window` is 3.

```
x     1    2    3    4
y     1    3    2    5
z   NaN  NaN  NaN  1.633
```

The line of the first three days is y = 1 + 0.5 * x. Their errors are -0.5, 1 and -0.5. The sum of the squares is 1.5, and with `window - 2 = 1` the standard deviation is 1.2247. The error of the last day is 5 - 3 = 2.

# What I will ask

- Why is it `window - 2`?
- With 1,000 different pairs, you find some with nice results just by luck. What do you do?
