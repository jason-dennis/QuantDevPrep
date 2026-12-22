# The story

Two strategies both made 10 % last year. The first one went up a little every day. The second one lost a third of the money in March and won it back later. We prefer the first one. The Sharpe ratio is the usual way to say this with a number: the average return, divided by how much the returns go up and down.

# What to build

- `sharpe_ratio(returns, risk_free=0.0)` returns the annualized Sharpe ratio as a `float`.

The parameters:

- `returns`: a pandas `Series` with one return for every trading day. A return of 0.01 means that the strategy won 1 % on this day.
- `risk_free`: the return per year that you get without any risk, for example 0.03 for 3 %.

# How it is calculated

- Ignore all missing returns, which are NaN.
- The average daily return is the mean of the remaining returns.
- The daily risk-free return is `risk_free / 252`, because a year has about 252 trading days. The constant `TRADING_DAYS` is already in the file.
- The risk is the sample standard deviation of the returns. This is the one that divides by n - 1.
- The result is (average daily return - daily risk-free return) / risk * square root of 252.

# When is there no result?

In these cases, the result is NaN:

- There are fewer than 2 returns that are not missing.
- All returns are equal. Then the risk is 0. Do not test whether the standard deviation is 0. Because of rounding errors, it can be a tiny number, and the result would be enormous.

# Example

```
sharpe_ratio(pd.Series([0.01, 0.03]))        -> 22.449944
sharpe_ratio(pd.Series([0.01, 0.03]), 0.252) -> 21.327447
sharpe_ratio(pd.Series([0.01, 0.01, 0.01]))  -> nan
```

In the first line, the average is 0.02 and the standard deviation is 0.0141421. The ratio of a day is 1.4142, and times the square root of 252, this is 22.45.

# What I will ask

- Why do we multiply by the square root of 252 and not by 252?
- `numpy.std` and `Series.std` give different results. Why, and does it matter here?
- When is the Sharpe ratio misleading?
