# What is new

At nine o'clock, the trades really happen.

- `open()` trades at the price from `indicate()` and returns who got how many pieces, as a list of `Fill`. Add this struct to your header:

```
struct Fill {
    int id;
    int quantity;
    bool operator==(const Fill&) const = default;
};
```

# Who gets something

Both sides together trade exactly the volume, so one side may get less than it wants.

- The buyer with the highest price is first. The seller with the lowest price is first.
- With the same price, the order that was added first is first.
- The last one may get only a part.

The list contains first all buyers in this order, and then all sellers in this order. Nobody with 0 pieces is in the list.

# After the auction

- An order that got everything is gone. Its id can be used again.
- An order that got a part stays with the rest. It keeps its place in time.
- The price of this auction is the new `reference`.
- If nothing can be traded, the list is empty, and nothing changes.

# Example

```
Auction a(100);
a.add(1, Side::Buy, 100, 10)
a.add(2, Side::Buy, 101, 10)
a.add(3, Side::Sell, 100, 15)
a.open()         -> {2, 10}, {1, 5}, {3, 15}
a.add(4, Side::Sell, 90, 9)
a.open()         -> {1, 5}, {4, 5}
```

# What I will ask

- What must be true for the sum of all quantities in the list?
