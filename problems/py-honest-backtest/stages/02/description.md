# The story

A strategy that trades every day looks great, until you pay for each trade. So the backtest has to include costs. And we want to see all steps in one table, so that we can check them.

# What to build

- `backtest(prices, signal, cost_bps)` returns a DataFrame with the same index as `prices`.

`prices` and `signal` are the same as in stage 1. `cost_bps` is the cost of trading in basis points, which are hundredths of a percent. With 10, we pay 0.1 % of the amount that we trade.

These are the columns, in this order:

- `position`: the signal of the day before, and 0 on the first day.
- `gross`: the return without costs. This is what `strategy_returns` calculates.
- `cost`: the change of the position compared with the day before, without its sign, times `cost_bps / 10000`. On the first day, it is 0.
- `net`: `gross` minus `cost`.
- `equity`: what one dollar from the beginning is worth at the end of this day. On each day, the value of the day before is multiplied by 1 + `net`. Before the first day, it is 1.

`strategy_returns` still works as before.

# Example

The signal is 1, 1, -1, 0, and `cost_bps` is 100, which is 1 %.

```
prices  position  gross  cost    net   equity
100          0      0    0      0      1
110          1      0.1  0.01   0.09   1.09
110          1      0    0      0      1.09
99          -1      0.1  0.02   0.08   1.1772
```

On the last day, the position changes from 1 to -1. This is a change of 2, so we pay 2 %. The price falls by 10 %, and because the position is negative, we win 10 %.

# What I will ask

- Two strategies have the same gross return. One of them trades ten times as often. How large may the costs be before you prefer the other one?
- Which costs are still missing here?
