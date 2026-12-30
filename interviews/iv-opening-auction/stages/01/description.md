# The story

Before the market opens, people send orders, but nothing is traded yet. At nine o'clock, the exchange chooses one price, and all trades happen at this price. It chooses the price at which the most pieces change hands.

# What to build

Write the class `Auction`.

- `Auction(reference)` gets the last price of yesterday.
- `add(id, side, price, quantity)` adds an order. A buyer pays at most `price`, and a seller wants at least `price`. It returns `false` and changes nothing if an order with this id is already there. Price and quantity are always positive.
- `cancel(id)` removes an order. It returns `false` if there is no such order.
- `indicate()` returns the best price and how many pieces would be traded, as a `Result`. Nothing is really traded.

# How the price is chosen

Only the prices of the orders that are there now can be chosen. For a price, count all pieces of the buyers who pay this price or more, and all pieces of the sellers who want this price or less. The smaller number is the volume.

- The price with the largest volume wins.
- If several have the same volume, the one with the smallest difference between both numbers wins.
- If this is also the same, the one that is nearest to `reference` wins.
- If this is also the same, the lower price wins.

If nothing can be traded, the result is `{0, 0}`.

# Example

```
Auction a(100);
a.add(1, Side::Buy, 102, 10)
a.add(2, Side::Buy, 100, 20)
a.add(3, Side::Sell, 99, 15)
a.add(4, Side::Sell, 101, 10)
a.indicate()     -> {100, 15}
```

At 100, there are 30 pieces to buy and 15 to sell. At 102, there would be 10 and 25. At 99, there are 30 and 15 too, but 100 is nearer to the reference.

# What I will ask

- How long does `indicate` take with many orders? How could it be faster?
