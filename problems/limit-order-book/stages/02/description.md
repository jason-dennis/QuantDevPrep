Now buyers and sellers meet. When an order arrives, it first trades with waiting orders of the other side, as long as the prices allow it. Only what is left goes into the book.

# Words used here

- The incoming order is the one that was just passed to `submit`.
- A resting order is one that is already waiting in the book.

# The rules

- An incoming buy order can trade with sell orders at its own price or lower. An incoming sell order can trade with buy orders at its own price or higher.
- The best price for the incoming order comes first: the lowest sell price for a buyer, the highest buy price for a seller.
- At the same price, the order that has waited longest comes first.
- Every trade happens at the price of the resting order. So the incoming order may get a better price than its limit.
- The quantity of a trade is the smaller of the two remaining quantities. Then the incoming order goes on with the next resting order, until it is filled or nobody is left at an allowed price.
- If the incoming order still has quantity left, the rest waits in the book at the order's own price.
- A resting order that is only partly filled stays in the book with its remaining quantity and keeps its place in the queue.
- An order that is completely filled is not in the book any more. `cancel` returns `false` for it, and its id can be used again.

# What changes

`submit` now returns the trades in the order in which they happened. There is one `Trade` for every resting order involved, with these fields:

- `resting`: the id of the resting order.
- `incoming`: the id of the incoming order.
- `price` and `quantity` of this trade.

The checks for bad orders, `best`, `volume_at` and `cancel` work as before.

# Example

```
submit({1, Sell, 101, 10})  -> {}
submit({2, Sell, 100, 5})   -> {}
submit({3, Buy, 101, 12})
    -> {{2, 3, 100, 5}, {1, 3, 101, 7}}
volume_at(Sell, 101)        -> 3
best(Buy)                   -> nullopt
```

Order 3 wants 12 shares for at most 101. It first gets the cheaper 5 from order 2 at 100, and then 7 from order 1 at 101. Now it is complete, so it never enters the book. Order 1 has 3 shares left.
