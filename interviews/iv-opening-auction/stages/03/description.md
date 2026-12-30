# What is new

Some people want to trade at any price. And yesterday, a typing mistake moved the opening price by 50 percent. This must not happen again.

- `add_market(id, side, quantity)` adds an order without a price. It accepts every price. It returns `false` if the id is already there.
- `set_limit(percent)` protects the auction. If the price from `indicate()` is more than `percent` percent away from the reference, `open()` returns an empty list and changes nothing. Exactly `percent` percent is still allowed. Without a call, there is no limit.

`indicate()` does not know the limit. It still shows the price.

# The new rules

- Orders without a price are before all others on their side. Among each other, the older one is first.
- They have no price, so they add no new price that can be chosen.
- If there are only orders without a price, the auction uses the reference as its price.
- `cancel` works for them too, and a part of them can stay after an auction.

# Example

```
Auction a(100);
a.add(1, Side::Buy, 120, 10)
a.add_market(2, Side::Buy, 5)
a.add(3, Side::Sell, 120, 8)
a.set_limit(10)
a.indicate()     -> {120, 8}
a.open()         -> empty, because 120 is 20 percent away
a.set_limit(20)
a.open()         -> {2, 5}, {1, 3}, {3, 8}
```

# What I will ask

- What did you have to change in your old code? What would you do differently from the beginning?
