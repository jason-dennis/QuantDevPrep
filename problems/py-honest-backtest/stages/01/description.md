# The story

A very old idea for trading: if the average price of the last few days is higher than the average of the last weeks, the price is probably rising, and we want to own the share. Otherwise, we own nothing. Before we use real money, we test the idea with old prices.

The most common mistake is to use a price before anybody could know it. We calculate the signal with today's closing price. So we can only buy after today's close, and the first return that we get is tomorrow's.

# What to build

- `crossover_signal(prices, fast, slow)` returns a `Series` with the same index as `prices`. The value is 1.0 on days when we want to own the share, and 0.0 on all others.
- `strategy_returns(prices, signal)` returns a `Series` with the same index. The value is the return of the strategy on this day.

The parameters:

- `prices`: a `Series` with one closing price for every day, in the order of time. No price is missing, and all of them are larger than 0.
- `fast` and `slow`: the number of days for the two averages. It raises a `ValueError` if `fast` is smaller than 1 or not smaller than `slow`.
- `signal`: a `Series` with the same index as `prices`, for example the result of `crossover_signal`. The values are the part of our money that we want to have in the share, from -1.0 to 1.0. A negative value means that we win if the price falls.

# How the signal is calculated

- The average of a day is the mean of the last `fast` or `slow` prices, including the price of this day.
- The signal is 1.0 if the fast average is larger than the slow average by more than 1e-9. The small number is there because of rounding errors.
- As long as there are fewer than `slow` prices, the signal is 0.0.

# How the returns are calculated

- The position of a day is the signal of the day before. On the first day, it is 0.
- The return of the share on a day is its price divided by the price of the day before, minus 1.
- The return of the strategy is the position times the return of the share. On the first day, it is 0.

# Example

```
prices                 10    11    12     9    9
crossover (1, 2)        0     1     1     0    0
strategy_returns        0     0  0.0909  -0.25   0
```

- On day 2, the fast average is 11 and the slow one is 10.5, so the signal is 1.
- We buy after the close of day 2. So we get the return of day 3, which is 12 / 11 - 1, but not the one of day 2.
- The signal of day 3 is still 1, so we also get the loss of day 4.

# What I will ask

- What would the result be if you used the signal of the same day? Why does it look so good?
- Can you really buy at the closing price that you used for the calculation?
