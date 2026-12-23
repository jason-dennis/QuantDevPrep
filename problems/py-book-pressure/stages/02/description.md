# The story

The bid is 10.0 with 900 pieces, and the ask is 10.2 with 100 pieces. The middle is 10.1. But most people would say that the price will rather rise: the 100 pieces are sold quickly, and 900 pieces want to buy. So we calculate two numbers that also look at the sizes.

# What changes

- `best_prices(updates, levels=1)` gets one more parameter, and the result gets three more columns after the others: `middle`, `fair` and `pressure`.

# The new columns

- `middle` is the average of bid and ask.
- `fair` is (bid * ask_size + ask * bid_size) / (bid_size + ask_size). It is always between bid and ask, and it is closer to the ask if there are more pieces on the side of the buyers.
- `pressure` is (B - S) / (B + S). B is the sum of the sizes at the `levels` best prices of the buyers, so the highest ones. S is the same for the `levels` best prices of the sellers, so the lowest ones. If a side has fewer prices, take all of them. The result is between -1 and 1.

# The rules

- If one of the two sides is empty, all three are NaN.
- `levels` is at least 1. Otherwise, raise `ValueError`.
- With `levels=5`, it is still almost as fast as before.

# Example

```
buy    10.0  900
buy     9.9  100
sell   10.2  100
sell   10.3  500

levels=1:  middle 10.1, fair 10.18, pressure 0.8
levels=2:  middle 10.1, fair 10.18, pressure 0.25
```

With two levels, B is 1000 and S is 600. So the pressure is 400 / 1600.

# What I will ask

- Somebody shows 100,000 pieces at a price far away and never wants to trade. How does this change your numbers?
- Why is the formula of `fair` crossed: bid with the size of the ask?
