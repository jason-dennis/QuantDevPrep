# The story

A market maker always has two prices: one at which they buy, and a higher one at which they sell. If somebody accepts both, one after the other, they have won the difference. It sounds like easy money. But the price often moves directly after a trade, in the direction of the other person. And if only sellers come, you own more and more of something that is falling.

# What is already there

`market.h` has the structs `Event` and `Quote`. All prices are whole ticks, and one tick is one cent.

# What to build

Write the class `Strategy`. A new object is created for each day.

- `on_event(event, position)` is called 200,000 times per day and returns your prices until the next event.

`event` tells you what everybody can see:

- `time`: microseconds since the beginning of the day.
- `best_bid` and `best_ask`: the best prices of all others.
- `trade` and `trade_size`: whether somebody has just bought or sold, and how many pieces.

`position` is how many pieces you have now. It is negative if you have sold more than you have bought.

A `Quote` has a `bid` at which you buy up to `bid_size` pieces, and an `ask` at which you sell up to `ask_size` pieces. A size of 0 means that you offer nothing on this side.

# The rules for your prices

- Each size is from 0 to 100.
- Your bid must be below `best_ask`, and your ask must be above `best_bid`. Your bid must be below your ask.
- A wrong quote ends the run, and you get no points.

# When do you trade?

- Sometimes, somebody comes and wants to buy 1 to 40 pieces. If your ask is lower than `best_ask`, they take everything from you, up to your size. If it is the same, you get half of it, rounded down. If it is higher, you get nothing. For sellers, it is the same with your bid.
- Each piece costs a fee of 0.1 ticks.
- Your position always stays between -500 and 500. What would go beyond that is not traded.

# How the price moves

- There is a true price that nobody can see. `best_bid` and `best_ask` are around it. Their distance changes over the day: 1, 3 or 5 ticks.
- After each trade, the true price moves in the direction of the trade, and more after large ones.
- Sometimes there are more buyers for a while, and sometimes more sellers. The price then slowly moves in this direction.
- Rarely, there is a sudden jump.

# The result

Your profit in dollars minus half of your largest loss from a peak. At the end, your position is valued at the true price.

# Points

- 0 points: the prices of the others, but only when they are 5 ticks apart.
- 100 points: a strategy that watches who is trading. You can get more.

# What I will ask

- What happens to your profit if your prices arrive one event too late?
- How would you find out whether your losses come from the position or from bad trades?
