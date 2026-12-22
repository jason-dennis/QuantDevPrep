Write the class `OrderBook`. It holds the orders of one instrument, for example one share, that are waiting for somebody to trade with.

In this first stage, nothing trades yet. You only store orders, remove them, and answer questions about them. Even if a buy price is higher than a sell price, both orders just wait.

# An order

The types are in `types.h`, which you cannot change. An `Order` has:

- `id`: a number chosen by the sender. It identifies the order.
- `side`: `Buy` or `Sell`.
- `price`: the limit of the order in ticks, the smallest price step. A buyer pays at most this price, and a seller wants at least this price. It can be 0 or negative.
- `quantity`: how many shares.

# What to build

- `submit(order)` puts the order into the book. It returns the list of trades that the order caused. In this stage, the list is always empty. It throws `std::invalid_argument` and changes nothing if the quantity is not positive, or if an order with the same id is waiting in the book, on either side.
- `cancel(id)` removes the order with this id and returns `true`. After that, the id can be used for a new order. It returns `false` if no order with this id is waiting.
- `best(side)` is the best price of all waiting orders on this side: the highest price for `Buy`, the lowest price for `Sell`. It is `nullopt` if no order is waiting on this side.
- `volume_at(side, price)` is the total quantity of all orders waiting on this side at exactly this price. It is 0 if there are none.

# Example

```
submit({1, Buy, 100, 10})  -> {}
submit({2, Buy, 100, 5})   -> {}
submit({3, Buy, 99, 7})    -> {}
submit({4, Sell, 102, 3})  -> {}
best(Buy)                  -> 100
best(Sell)                 -> 102
volume_at(Buy, 100)        -> 15
cancel(1)                  -> true
volume_at(Buy, 100)        -> 5
cancel(1)                  -> false
```

# Speed

- About 95% of all orders are cancelled, and 200,000 orders can wait at the same price. So `cancel` must not search through the orders of a price.
- `best` and `volume_at` are called all the time. They must not add anything up.

# What I will ask

Why should a price never have a floating point type?
