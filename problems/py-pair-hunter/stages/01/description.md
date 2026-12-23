# The story

Two companies sell the same product in the same country. Their shares usually move together: when one of them rises by 1 dollar, the other one rises by about 2. We want to know this relation as exactly as possible, as a line: y = alpha + beta * x.

# What to build

- `fit_line(x, y)` returns the two numbers `alpha` and `beta` as normal Python floats. `x` and `y` are pandas Series with prices. Their index contains the dates.

The best line is the one for which the sum of (y - alpha - beta * x)² over all days is as small as possible.

# The rules

- The two Series do not always have the same dates, and there can be NaN in them. Only use the dates on which both have a price.
- The dates are unique in each Series, but not always sorted.
- If there are fewer than 2 such dates, or if `x` has the same price on all of them, both results are NaN.
- `x` and `y` themselves do not change.
- Use only numpy and pandas. Write the formula yourself, without `polyfit` or `lstsq`.
- Prices can be large, for example 1,000,000 with small changes. The result has to be exact there too.

# Example

```
        x     y
Mon     1     5
Tue     2     7
Wed   NaN     8
Thu     4    11
Fri           99      (no x on this day)

fit_line(x, y)    -> (3.0, 2.0)
```

Only Monday, Tuesday and Thursday count. They are exactly on the line y = 3 + 2 * x.

# What I will ask

- What changes if you exchange `x` and `y`? Is the new beta simply 1 / beta?
- Both prices rise over the years for different reasons. What does the line tell you then?
