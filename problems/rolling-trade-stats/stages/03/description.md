One wrong trade at a crazy price moves the average. The median is more robust, so the strategy wants that too.

# What I need

- `median(now)` returns a `std::optional<double>`: the price in the middle if all trades in the window are sorted by price. Every trade counts once, whatever its quantity.
- With an even number of trades, it is the average of the two prices in the middle.
- Without trades it is `nullopt`.

Constant time is not realistic here. Logarithmic time per operation is fine, but sorting the window for every question is not.
