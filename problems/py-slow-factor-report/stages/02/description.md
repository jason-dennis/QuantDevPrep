# The story

The spread looks good. But if the best shares are different ones every day, we have to sell and buy everything every day, and the costs eat the profit. So we also need to know how much the group of the best shares changes.

# What to build

- `turnover(data)` returns a `Series`. The index has all days in rising order, and the value says how much of the best group is new on this day. `data` is the same as for `factor_report`.

# How it is calculated

- The best group of a day has the shares with the highest adjusted signals. It is exactly the same group as in stage 1, with the same number of shares and the same order for equal signals.
- The value of a day is the number of shares in its best group that were not in the best group of the day before, divided by the number of shares in its best group.
- The day before is the previous day that appears in `data`, also if there are weeks between them.
- For the first day, the value is NaN.

# The rules

- 500,000 rows take a few seconds at most.
- `factor_report` still works, and the calculation of the groups exists only once in your code.

# Example

The best groups are:

```
March 2    A, B
March 3    B, C       turnover 0.5
March 4    B, C       turnover 0.0
March 9    D, E, F    turnover 1.0
```

On March 3, only C is new. That is one of two shares. The value of March 2 is NaN.

# What I will ask

- The turnover is 0.4 per day, and trading costs 0.1 %. How much does this cost per year?
- How could you reduce the turnover without changing the signal?
