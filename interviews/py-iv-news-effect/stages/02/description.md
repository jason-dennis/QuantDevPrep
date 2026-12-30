# What is new

You have a table with many events. On average, the share rises by 0.4 percent on day 0. Is this an effect, or luck?

Write the function `average_effect(windows)`. `windows` is a table like the one from `event_returns`, with at least two rows. It returns a DataFrame with one row for each column of `windows` and with these columns:

- `mean`: the average over all events
- `error`: the standard error of this average. This is the standard deviation of the column, calculated with n - 1, divided by the square root of n
- `t`: `mean` divided by `error`
- `total`: the sum of `mean` from the first column until this one

# Example

```
windows    0     1        average_effect(windows)
0       0.01  0.02            mean  error    t  total
1       0.03  0.00        0   0.02   0.01  2.0   0.02
                          1   0.01   0.01  1.0   0.03
```

# What I will ask

- A `t` of 2 is often called significant. You have looked at 11 days around the event, and one of them has 2.1. What do you say?
- What does it mean if `total` rises before day 0?
