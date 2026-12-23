# The story

A trader buys 100 shares for 50 dollars, then 100 more for 52, and then sells 150 for 55. How much did they win? That depends on which shares were sold. The usual rule is "first in, first out": the shares that were bought first are sold first. So 100 shares win 5 dollars each, and 50 shares win 3 dollars each.

# What to build

Write the class `PositionKeeper`. It works for many symbols, and they do not affect each other.

- `trade(symbol, quantity, price)` stores one trade. `symbol` is the name of the share. `quantity` is the number of pieces, positive for a buy and negative for a sell. It is never 0. `price` is the price of one piece in cents, and it is never negative.
- `position(symbol)` returns how many pieces the trader has now. This is the sum of all quantities.
- `realized(symbol)` returns the profit of everything that was closed, in cents. It is negative for a loss.

For a symbol without any trade, both return 0.

# How a trade is handled

A trader can also sell pieces that they do not have. Then the position is negative, and they hope that the price falls. This is called a short position.

- If the trade has the same direction as the position, or if the position is 0, it opens new pieces. They are remembered with their price.
- If it has the opposite direction, it closes open pieces, the oldest ones first.
- For every closed piece, there is a profit. If it was bought first and is sold now, the profit is the price of this trade minus the old price. If it was sold first and is bought back now, it is the old price minus the price of this trade.
- If the trade is larger than the position, it closes everything, and the rest opens a new position in the other direction, at the price of this trade.

# The rules

- All results fit into 64 bits.
- One trade can close many old ones, but every open piece is closed only once. So do not go through all old trades each time.

# Example

```
trade("X", 100, 50)
trade("X", 100, 52)
trade("X", -150, 55)
position("X")  -> 50
realized("X")  -> 650     // 100 * 5 + 50 * 3
trade("X", -80, 51)       // closes 50, opens -30
position("X")  -> -30
realized("X")  -> 600     // 50 * -1
trade("X", 30, 45)        // closes the short position
realized("X")  -> 780     // 30 * 6
```

# What I will ask

- Another rule uses the average price of all open pieces. What changes in your class?
- Why does the choice of the rule not change the profit when everything is closed at the end?
