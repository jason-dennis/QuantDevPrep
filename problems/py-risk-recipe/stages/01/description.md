# The story

The risk of a share changes. A calm year tells us little about the risk of next week if the last month was wild. But if we only used the last month, we would have very few days. The solution: use all days, but give older ones a smaller weight.

# What to build

- `covariance(returns, half_life)` returns a DataFrame with the covariances. `returns` is a DataFrame: each row is a day, the oldest one first, and each column is a share. The rows and the columns of the result are the shares, in the same order.

# How it works

- First, remove all days on which at least one share has NaN.
- The last remaining day has the age 0, the one before it 1, and so on. The weight of a day is 0.5 to the power of (age / `half_life`). So after `half_life` days, a day counts only half. Then divide all weights by their sum.
- The weighted mean of a share is the sum of weight * return over all days.
- The covariance of two shares is the sum of weight * (return of the first one - its mean) * (return of the second one - its mean). On the diagonal are the variances. There is no correction with n - 1.

# The rules

- `half_life` can be a float. If it is not larger than 0, or if fewer than 2 days remain, raise `ValueError`.
- `returns` does not change.
- 2,000 days and 500 shares take less than about a second. So no loop over pairs of shares.

# Example

`half_life` is 1.

```
          A    B
day 1     1    2
day 2   nan    5
day 3     3    2
day 4     3    8
```

Day 2 is removed. The weights are 1/7, 2/7 and 4/7. The means are 19/7 for A and 38/7 for B. The result is:

```
          A       B
A       0.490   0.980
B       0.980   8.816
```

# What I will ask

- Why do we remove the whole day and not only the missing number?
- How would you choose the half life?
