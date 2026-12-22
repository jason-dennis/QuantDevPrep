# The story

We want to know how strongly a share follows the market. If the market rises by 1 %, does the share usually rise by 0.5 % or by 2 %? Every day gives us one point: the return of the market is `x`, and the return of the share is `y`. We look for the line that fits these points best.

# What to build

- `fit_line(x, y)` returns a pair of two `float` values: the intercept and the slope of the best line.

The parameters:

- `x`: a list or a NumPy array with one number for every point.
- `y`: a list or a NumPy array of the same length.

# What is the best line?

A line gives an estimate for each point: intercept + slope * x. The error of a point is its `y` minus this estimate. The best line is the one with the smallest sum of all squared errors. There is a formula for it:

- The slope is the sum of (x - mean of x) * (y - mean of y) over all points, divided by the sum of (x - mean of x) squared.
- The intercept is the mean of y minus the slope times the mean of x.

# The rules

- If `x` or `y` of a point is NaN, ignore this point completely. The means are calculated without it.
- Raise a `ValueError` if `x` and `y` have different lengths, if fewer than 2 points are left, or if all `x` values that are left are equal. Then there is no best line.
- The numbers can be large. The tests use `x` values around 1,000,000,000 that differ only by a few units. The result still has to be right.
- Do not use a loop over the points. One million points take less than a second.

# Example

```
fit_line([1, 2, 3, 4], [3, 5, 7, 9])    -> (1.0, 2.0)
fit_line([0, 1, 2], [0, 0, 3])          -> (-0.5, 1.5)
fit_line([1, 1, 1], [1, 2, 3])          -> ValueError
```

# What I will ask

- Where does the formula come from?
- What happens to the line if a single point is far away from all others?
