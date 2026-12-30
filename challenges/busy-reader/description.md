# The story

Your program gets new prices for 30,000 shares and options and sends them to a customer with a slow connection. Every step, five prices change, but you can publish only one. So the customer always sees some old prices. A queue does not help here: it would only get longer, and the customer would get prices from an hour ago. Every real price server has this problem. The solution is called conflation: forget the old prices, and choose well which new one is sent next.

# What is already there

`market.h` has the number of symbols, `kSymbols` = 30,000, and `kNothing` = -1.

# What to build

Write the class `Strategy`. A new object is created for each day. A day has 300,000 steps.

- `Strategy(weights, prices)` gets for each symbol how important it is, and its first price. The customer already knows the first prices.
- `on_price(symbol, price)` is called when a price has changed. `symbol` is from 0 to 29,999. This happens up to five times per step.
- `publish()` is called once at the end of each step. It returns the symbol whose current price is sent to the customer, or `kNothing`.

# How the prices change

- A few symbols change very often, and most of them rarely. You have to find out which.
- Some prices move randomly, some in small and some in large steps.
- About a third of the prices jump up and down between two values all the time, and only their middle moves slowly.

# The result

The error of a symbol is its weight * the distance between the current price and the published one. The result is the average error over all symbols and all steps, as a negative number. -0.5 is better than -1.

# Points

- 0 points: one symbol after the other, again and again.
- 100 points: a strategy that also thinks about what will happen after publishing. You can get more.

# The time limit

It is 10 seconds for all 10 days together. If you look at all symbols in every step, you will not make it.

# What I will ask

- You publish a symbol that will change again in the next step. What did you win?
- What would change if the connection became ten times faster?
