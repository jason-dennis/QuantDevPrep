# The story

Now the table is useful. Which mix of shares has the lowest risk? And if somebody already has a mix: which share is responsible for most of its risk? The answer is often surprising. A share with 10 percent of the money can cause half of the risk.

# What to build

A mix is a Series: the index are the names of the shares, and the values are the weights, so the part of the money for each share. `matrix` is always a covariance matrix as in stage 1.

- `volatility(weights, matrix)` returns the standard deviation of the mix as a float. The variance of a mix is the sum over all pairs i and j of weight i * weight j * covariance of i and j.
- `safest_mix(matrix)` returns the weights with the smallest variance. Their sum is 1. Weights can be negative: this means that the share is sold. The order is the one of `matrix`.
- `risk_shares(weights, matrix)` returns which part of the variance comes from which share. The part of share i is weight i * (sum over all j of covariance of i and j * weight j) / variance of the mix. The sum of all parts is 1. The order is the one of `matrix`.

# The rules

- The names in `weights` can have a different order than in `matrix`. What counts are the names, not the positions.
- If the names are not the same, `volatility` and `risk_shares` raise `ValueError`.
- A variance that is slightly negative because of rounding counts as 0 in `volatility`.
- For `safest_mix`, the matrix can be inverted. For `risk_shares`, the variance is larger than 0.
- Do not calculate the inverse of a matrix. Solving a system of equations is faster and more exact.

# Example

```
matrix      A      B
A        0.04      0
B           0   0.01

safest_mix(matrix)            -> A 0.2, B 0.8
volatility(that, matrix)      -> 0.0894
risk_shares({A 0.5, B 0.5})   -> A 0.8, B 0.2
```

The formula for the safest mix: solve matrix * z = (1, 1, ..., 1), and divide z by its sum.

# What I will ask

- Two shares are almost identical. What does the safest mix look like then, and would you buy it?
- In the safest mix, what is special about the risk shares?
