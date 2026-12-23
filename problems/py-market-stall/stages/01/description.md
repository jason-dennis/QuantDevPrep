# The story

You sell apples at a market, but you also buy apples from everybody who comes. There is a true price that everybody knows, and it changes during the day. You buy for a bit less and sell for a bit more. If a seller and a buyer come one after the other, you have won the difference without any risk. This is what a market maker does with shares.

# What to build

- `run_day(true_prices, sellers, buyers, margin)` returns a DataFrame with one row for each step of the day.

All three lists have the same length, one element for each step:

- `true_prices`: the true price in this step.
- `sellers`: the lowest price that a seller accepts in this step, or `None` if no seller comes.
- `buyers`: the highest price that a buyer pays in this step, or `None` if no buyer comes.

`margin` is the distance between your prices and the true price. It is larger than 0.

# What happens in one step

- You show two prices. The bid is the true price minus `margin`: for this price you buy. The ask is the true price plus `margin`: for this price you sell.
- If there is a seller who accepts the bid or less, you buy one piece and pay the bid.
- If there is a buyer who pays the ask or more, you sell one piece and get the ask.
- Both can happen in the same step. Both prices were fixed before.

You can also sell pieces that you do not have. Then your stock is negative, and you owe somebody these pieces.

# The result

The index is 0, 1, 2 and so on. The columns are:

- `bid`, `ask`: your prices in this step.
- `stock`: how many pieces you have after this step. You begin with 0.
- `cash`: your money after this step. You begin with 0, and it can be negative.
- `wealth`: `cash` plus `stock` * the true price of this step.

# The rules

- Raise `ValueError` if `margin` is not larger than 0, or if the lists have different lengths.
- For empty lists, the result has no rows, but all columns.

# Example

`margin` is 1.

```
true price   seller   buyer      bid   ask   stock   cash   wealth
    10          8      none        9    11       1     -9        1
    12       none        14       11    13       0      4        4
    12         11        12       11    13       1     -7        5
```

In the last step, the buyer pays only 12, and you want 13.

# What I will ask

Where does the profit come from, and when do you lose money?
