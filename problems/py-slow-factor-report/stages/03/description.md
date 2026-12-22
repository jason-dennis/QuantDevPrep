# The story

The spread only looks at the best and the worst fifth. Researchers also want to know if the signal says something about all the shares in between. The usual number for this is the information coefficient: the correlation between the order of the signals and the order of the returns.

# What to build

- `information_coefficient(data)` returns a `Series`. The index has all days in rising order, and the value is the rank correlation of this day. `data` is the same as before.

# How it is calculated

For every day:

- Give each share a rank by its adjusted signal from stage 1. The smallest one gets the rank 1, the next one 2, and so on. If several are equal, they all get the average of their ranks. So here, the symbol does not decide.
- Do the same with `next_return`.
- The result is the normal correlation (Pearson) between these two lists of ranks: the sum of (x - mean of x) * (y - mean of y), divided by the square root of the sum of (x - mean of x) squared times the sum of (y - mean of y) squared.

# The rules

- If all shares of a day have the same adjusted signal, or the same `next_return`, there is no correlation, and the value is NaN. This includes days with only one share.
- 500,000 rows take a few seconds at most.

# Example

On one day, there are four shares in one sector:

```
signal        1     2     3     3
next_return   0.01  0.03  0.02  0.05

ranks         1     2     3.5   3.5
              1     3     2     4       -> 0.632456
```

# What I will ask

- An average of 0.03 is considered good here. Why is such a small number useful?
- Why do we use ranks and not the values themselves?
