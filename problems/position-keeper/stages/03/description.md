# The story

Sometimes the exchange cancels a trade afterwards, for example because somebody typed a wrong price. This is called a bust. Then everything has to look as if this trade had never happened. But other trades came after it, and with "first in, first out", they may now close different pieces.

# What to build

- `std::size_t trade(symbol, quantity, price)` now returns the number of the trade. The first trade of the object gets the number 0, the next one 1, and so on, for all symbols together.
- `bool bust(std::size_t id)` cancels the trade with this number. It returns `true`, or `false` if there is no such trade or if it was already cancelled. Then nothing changes.

# The rules

- After `bust`, all methods return exactly what they would return if this trade had never been made. All other trades stay in their order, and the current prices do not change.
- The numbers of the other trades stay the same.
- `bust` may take time proportional to the number of trades of this symbol, but not of the other symbols.
- All other methods are as fast as before.

# Example

```
trade("X", 10, 100)    -> 0
trade("X", 10, 200)    -> 1
trade("X", -10, 210)   -> 2
realized("X")          -> 1100   // sold the ones from trade 0
bust(0)                -> true
realized("X")          -> 100    // now the ones from trade 1
position("X")          -> 0
bust(0)                -> false
```

# What I will ask

- A trader has a million trades in one symbol, and most busts are for very recent trades. How can you make `bust` faster?
- What would you change if every correction had to be visible later, for the regulator?
