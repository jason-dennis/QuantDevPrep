# The story

People tell the exchange at which price they want to buy or sell, and how many pieces. For each price, the exchange adds everything up and shows the total size. This list is called the order book. We only receive the changes: "at the price 10.1, there are now 300 pieces for sale".

Most important are the two best prices. The bid is the highest price at which somebody wants to buy. The ask is the lowest price at which somebody wants to sell.

# What to build

- `best_prices(updates)` returns a DataFrame with one row for each update.

`updates` is a DataFrame. Its rows are in the right order. The columns are:

- `time`: the time of the change.
- `side`: `"buy"` or `"sell"`.
- `price`: the price that has changed.
- `size`: the new total size at this price, a whole number. It replaces the old one. 0 means that nobody wants to trade at this price any more.

# The result

The columns, in this order: `time`, `bid`, `bid_size`, `ask`, `ask_size`. The index is the one of `updates`. Each row shows the situation directly after this update. If there is nobody on a side, its price is NaN and its size is 0.

# The rules

- At the beginning, the book is empty.
- An update with the size 0 for a price that is not in the book changes nothing, but it still gets a row.
- The same price always comes as exactly the same float.
- It can happen for a moment that the bid is higher than the ask. Just show it.
- 200,000 updates with 2,000 different prices take less than a few seconds. So do not search through all prices after each update.

# Example

```
side   price  size        bid  bid_size    ask  ask_size
buy     10.0   500       10.0       500    nan         0
sell    10.2   100       10.0       500   10.2       100
buy     10.1    50       10.1        50   10.2       100
buy     10.1     0       10.0       500   10.2       100
sell    10.2   300       10.0       500   10.2       300
```

# What I will ask

- Which data structure do you use, and how long does each kind of update take?
- One update gets lost on the way. How would you notice it, and what then?
