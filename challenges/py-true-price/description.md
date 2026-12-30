# The story

You need the price of one share, right now, for all your calculations. Five sources tell you the price, and they never agree. One is exact but late. One is fast but shakes. One is always a few cents too high. And from time to time, each of them says complete nonsense. If your price is wrong, everything that you build on it is wrong too.

# What to build

Write the class `Strategy`. A new object is created for each day. A day has 4,000 steps.

- `Strategy(sources)` gets the number of sources, 5.
- `estimate(prices)` is called in each step. `prices` is a list with one price for each source, or `None` if this source says nothing in this step. It returns what you think the true price is now.

# How the sources are wrong

- Each source has its own noise. Some are much more exact than others.
- Each source has its own delay, from 0 to 10 steps.
- Each source has a small offset that is the same for the whole day. All five offsets together are 0.
- Rarely, a price is nonsense, for example 0 or ten times too large.
- Once a day, each source is stuck and repeats the same price for a while.

Nobody tells you which source is which.

# The true price

It moves in small random steps. A few times per day, it really jumps. So not every large change is a mistake.

# The result

The average distance between your price and the true one in cents, with a minus. An error counts as at most 500 cents. The first 50 steps do not count.

# Points

- 0 points: the middle one of the last five prices.
- 100 points: a strategy that learns how good each source is. You can get more.

# What I will ask

- One source suddenly says something completely different. Is it wrong, or is it the first one that knows?
- How can you measure the noise of a source without knowing the true price?
