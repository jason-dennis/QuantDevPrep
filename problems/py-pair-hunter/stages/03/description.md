# The story

A large positive z-score means that y is too expensive compared to x. Then we sell y and buy x, and hope that they come together again. A large negative z-score means the opposite.

If we bought and sold at the same limit, a small movement around it would make us trade every day. So there are two limits: one to enter, and a smaller one to leave.

# What to build

- `positions(z, enter, leave)` returns a Series of whole numbers with the same index as `z`. 1 means that we own the pair: we have bought y and sold x. -1 means that we have sold the pair, and 0 means nothing. `enter` is larger than `leave`, and `leave` is at least 0.
- `pair_profit(x, y, window, enter, leave)` returns a Series with the profit of each day, for the dates on which both have a price.

# How `positions` works

We begin with 0 and go through the days in order. On each day, first the position can end, and then a new one can begin:

- If the position is 1 and z >= -leave, it becomes 0. If the position is -1 and z <= leave, it becomes 0.
- If the position is 0 now and z >= enter, it becomes -1. If it is 0 now and z <= -enter, it becomes 1.
- If z is NaN, the position stays as it is.

So on one day, the position can change from 1 directly to -1.

# How `pair_profit` works

- The z-scores come from `z_scores(x, y, window)`, and the positions from `positions`.
- We see a signal in the evening, so we have the position of a day only on the next day. The position that we hold on day t is the one from day t - 1, and on the first day it is 0.
- When the held position changes to 1 or -1, we fix beta: it is the beta of the line that was used for the z-score of the signal day, so the day before. This beta stays the same until the held position changes again.
- The profit of a day is held position * (change of y - beta * change of x). The change is the price of this day minus the price of the day before. If the held position is 0, the profit is 0.

# Example

`enter` is 2 and `leave` is 0.5.

```
z          0    2.1   1.0   nan   0.4  -2.0  -0.6   2.5
position   0   -1    -1    -1     0     1     1    -1
```

# What I will ask

- Why must beta not change while we hold the position?
- Which costs are missing here? For which of the two limits are they most important?
