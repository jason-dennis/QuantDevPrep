# The story

An index is a mix of 2,000 shares. You can buy the index itself, or you can buy all of its shares. Both should cost the same, but they are traded at different places. So for a moment, the index can be a bit too expensive or too cheap. Whoever notices this first sells the expensive side and buys the cheap one. This is called index arbitrage.

# What is already there

`market.h` has the struct `PriceUpdate`. `stock` is the number of a share from 0 to 1,999, or `kIndex` for the index itself. `price` is the new price in whole cents.

# What to build

Write the class `Strategy`. A new object is created for each day.

- `Strategy(weights, prices, index)` gets the weight of each share in the index, the first price of each share and the first price of the index.
- `on_update(update)` is called for each new price, 1,000,000 times per day. It returns the position that you want to have now, from -100 to 100.

A position of 1 means: one index bought, and all of its shares sold in the right amounts. -1 is the opposite. You do not have to care about the single shares.

# What is the basket worth?

It is the sum of weight * price over all 2,000 shares. The weights together are 1. The premium is the price of the index minus this sum.

- If you have the position 1 and the premium rises by 10 cents, you have won 10 cents.
- Each change of the position by 1 costs `kCost` = 30 cents. So it costs 60 cents to go in and out again.

# How the premium moves

- It moves up and down and comes back to a normal value after some time.
- This normal value is not always 0. It changes slowly over the day.

# The result

Your profit in dollars minus half of your largest loss from a peak.

# Points

- 0 points: a simple strategy with fixed limits.
- 100 points: a strategy that follows the normal value. You can get more.

# The time limit

It is short: 5 seconds for all days together, and there are 20 of them. A solution that calculates the complete sum after each update does not make it.

# What I will ask

- After a million updates, your sum has small rounding errors. Is this a problem, and what could you do about it?
- In reality, you cannot buy 2,000 shares at the same moment. What can go wrong?
