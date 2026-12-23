# The story

On some days, only sellers come. In the evening, you have a hundred apples, and the price falls. To avoid that, you change your prices as soon as your stock is not 0: if you have too many, you make both prices lower. Then fewer sellers and more buyers come.

# What changes

`run_day` gets two more parameters at the end:

- `lean=0.0`: how strongly you react to your stock, at least 0.
- `limit=None`: the largest stock that you allow, a whole number of at least 0. `None` means no limit.

# The new rules

- In each step, your middle price is the true price minus `lean` * your stock before this step. The bid is the middle price minus `margin`, and the ask is the middle price plus `margin`.
- You do not buy if your stock before this step is `limit` or more. You do not sell if it is -`limit` or less. The two prices in the result are still calculated in the same way.
- Both decisions depend on the stock before the step. So with a stock of `limit`, you do not buy, even if you sell in the same step.
- `wealth` still uses the true price.
- A negative `lean` or `limit` raises `ValueError`.

# Example

`margin` is 1, and `lean` is 0.5.

```
true price   seller   buyer      bid    ask   stock   cash
    10          0      none      9.0   11.0       1   -9.0
    10          0      none      8.5   10.5       2  -17.5
    10       none      10.1      8.0   10.0       1   -7.5
```

In the third step, the ask is only 10, because you already have 2 pieces. Without `lean`, the buyer would not have bought anything.

# What I will ask

- What does it cost you to lean very strongly?
- If you have to get rid of your stock at the end of the day, how would you change `lean` during the day?
