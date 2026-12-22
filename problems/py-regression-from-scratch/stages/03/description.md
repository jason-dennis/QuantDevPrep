# The story

The slope between a share and the market is called beta. It changes over the years, because companies change. So we want to see it for each day, calculated only from the most recent points. We have minute data with a million points, and a new regression for each of them is far too slow.

# What to build

- `rolling_beta(x, y, window)` returns a NumPy array with the same length as `x`. The value at each position is the slope of the best line through the last `window` points. The point at this position is the last one of them.

The parameters:

- `x` and `y`: as in stage 1, but without missing values.
- `window`: the number of points for each line.

# The rules

- The first `window - 1` values are NaN. If there are fewer than `window` points in total, all values are NaN.
- Raise a `ValueError` if `x` and `y` have different lengths, or if `window` is smaller than 2.
- In each window, there are at least two clearly different values of `x`.
- The slope is the same one that `fit_line` returns for these points. The tests allow a difference of 1e-6.
- `x` and `y` can be prices around 10,000 that change only a little. Be careful with rounding errors.
- 1,000,000 points take less than two seconds, for any `window`. So the time must not depend on `window`.

# Example

```
rolling_beta([1, 2, 3, 4], [2, 4, 5, 5], 3)
    -> nan, nan, 1.5, 0.5
```

The last window has the points (2, 4), (3, 5) and (4, 5).

# What I will ask

- What happens to the rounding errors after a million steps? How would you notice it?
- How would you do this live, with one new point per second?
