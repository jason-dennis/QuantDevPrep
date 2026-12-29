# The story

Two companies sell almost the same product. If one share rises, the other one usually rises too. Sometimes they drift apart for a while and then come together again. You can earn money with that: sell the expensive one and buy the cheap one. But nobody tells you what "expensive" means, and every trade costs a fee.

# What to build

Write the class `Strategy`. A new object is created for each period, without parameters. A period has 3,000 steps.

- `positions(price_a, price_b)` is called once per step with the two current prices. It returns two numbers: how many shares of A and of B you want to have now. Each of them is between -100 and 100. A negative number means that you have sold shares that you do not own.

You trade the difference to your last positions at exactly these prices.

# How the prices move

- A moves randomly. Nobody can predict it.
- B is about: a constant + ratio * A + a distance.
- The ratio is between 0.6 and 1.4 at the beginning, different in each period, and it changes slowly.
- The distance goes away from 0 and comes back. How fast this happens is different in each period.

# The rules

- A fee of 0.04 percent is taken from the value of everything that you buy or sell.
- At the end, your positions are valued at the last prices, without a fee.

# The result

Your profit at the end minus half of your largest loss. The largest loss is the largest fall from an earlier peak of your wealth, which begins at 0.

# Points

- 0 points: a simple strategy that only looks at the difference B - A.
- 100 points: a strategy that learns the ratio while it is trading. You can get more.

# What I will ask

- What is the risk if you hold only B and not A?
- The strategy earns money in the practice periods. How can you be sure that you have not just found numbers that fit to these periods?
