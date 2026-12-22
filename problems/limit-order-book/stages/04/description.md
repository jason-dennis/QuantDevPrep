A client wants to sell 100,000 shares without showing it. An iceberg order shows only a small part of its quantity.

# What I need

```
std::vector<Trade> submit_iceberg(const Order& order, Quantity display)
```

- When it arrives, an iceberg trades like a `Day` order with its full quantity.
- What is left waits in the book in slices. Only the current slice is visible, with at most `display` shares.
- When the visible slice is completely filled, the next slice appears immediately. It is a new arrival at this price: it goes to the end of the queue.
- An incoming order can trade with several slices of the same iceberg. Every slice is a separate trade.
- `volume_at` counts only what is visible. `cancel` removes the whole order.
- A FOK order may count on hidden quantity, because it can really trade with it.
- `display` must be positive, otherwise throw `std::invalid_argument`. If it is larger than the quantity, everything is visible.

# Example

```
submit_iceberg({1, Sell, 100, 25}, 10)
submit({2, Sell, 100, 5})
volume_at(Sell, 100)      -> 15
submit({3, Buy, 100, 18}) -> {{1, 3, 100, 10}, {2, 3, 100, 5}, {1, 3, 100, 3}}
volume_at(Sell, 100)      -> 7
```
