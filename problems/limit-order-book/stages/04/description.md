A client wants to sell 100,000 shares. If everybody could see that, the price would fall. An iceberg order solves this: it shows only a small part of its quantity, and the rest stays hidden.

# What to build

Add one method to `OrderBook`:

```
std::vector<Trade> submit_iceberg(
    const Order& order, Quantity display)
```

- `order.quantity` is the full quantity, visible and hidden together.
- `display` is the largest quantity that may be visible at one time.
- It returns the trades that the order caused when it arrived.
- It throws `std::invalid_argument` and changes nothing in the same cases as `submit`, and also if `display` is not positive.

# When the iceberg arrives

It first trades like a `Day` order, with its full quantity. `display` does not matter here. If something is left, the rest waits in the book in slices.

# While the iceberg waits

- Only one slice is visible at a time. The rest is hidden.
- A slice has `display` shares, or everything that is left if that is less. So if `display` is larger than the rest, the whole rest is visible.
- A slice that is only partly filled keeps its place in the queue, like every other order.
- When the visible slice is completely filled, the next slice becomes visible immediately. It counts as a new arrival: it goes to the end of the queue at this price.
- The incoming order goes on with whoever is now first at this price. So it can trade with several slices of the same iceberg. Each slice is a separate `Trade` with the id of the iceberg.

# What the other methods see

- `volume_at` counts only the visible slice.
- `cancel` removes the whole order, including the hidden part.
- A FOK order counts visible and hidden quantity, because it can really trade with both.

# Example

```
// 10 visible, 15 hidden
submit_iceberg({1, Sell, 100, 25}, 10)  -> {}
submit({2, Sell, 100, 5})               -> {}
// 10 of order 1 and 5 of order 2
volume_at(Sell, 100)                    -> 15
submit({3, Buy, 100, 18})
    -> {{1, 3, 100, 10},
        {2, 3, 100, 5},
        {1, 3, 100, 3}}
// 5 more are still hidden
volume_at(Sell, 100)                    -> 7
```

Order 3 takes the first slice of order 1. The next slice of 10 goes behind order 2, so order 2 is next with 5. The last 3 shares come from the second slice, which then has 7 left.
