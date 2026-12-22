# The story

A strategy won 40 % in three years. That sounds good. But in the second year, it had lost half of the money, and it took 14 months to get it back. Most clients would have left by then. So we need more than the final result.

# What to build

- `summary(net)` returns a dictionary with four numbers. `net` is the column `net` from `backtest`, one return for each day. It has at least 2 values.

These are the keys:

- `"total_return"`: the return over the whole time. It is the last equity minus 1.
- `"volatility"`: the sample standard deviation of the daily returns, times the square root of 252. The sample standard deviation divides by n - 1.
- `"max_drawdown"`: the largest loss from a peak, as a positive number. 0.25 means that we once had 25 % less than at the best moment before.
- `"longest_drawdown"`: the largest number of days in a row without a new peak, as an `int`.

# How the drawdown is calculated

- The equity is 1 before the first day. After that, it is multiplied by 1 + `net` every day, as in `backtest`. The 1 at the beginning counts as a peak too.
- The peak of a day is the largest equity so far, including the beginning and the day itself.
- The drawdown of a day is 1 minus equity divided by peak.
- `max_drawdown` is the largest drawdown of all days, and 0 if there was never a loss.
- For `longest_drawdown`, count the days since the equity was last equal to its peak. On a day when it is at the peak, this number is 0. The result is the largest of these numbers.

# Example

```
net       0.1   -0.5    0.2    0.0    1.0
equity    1.1   0.55   0.66   0.66   1.32
peak      1.1    1.1    1.1    1.1   1.32
drawdown    0    0.5    0.4    0.4      0
days        0      1      2      3      0
```

The result is a total return of 0.32, a maximum drawdown of 0.5 and a longest drawdown of 3 days.

If the strategy loses 10 % on the very first day, the drawdown is already 0.1, because the peak is the 1 from the beginning.

# What I will ask

- Two strategies have the same volatility, but very different drawdowns. How is that possible?
- Which of these numbers gets worse if you only test for a longer time?
