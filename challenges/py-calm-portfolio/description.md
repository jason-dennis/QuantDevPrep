# The story

You manage money and may invest in 20 shares. Every evening, you decide how the money is divided for the next day. Your customers want profit, but if they lose too much on the way, they take their money away. So you look for a portfolio that grows calmly.

# What to build

Write the class `Strategy`. A new object is created for each period of three years.

- `Strategy(stocks)` gets the number of shares, 20.
- `weights(returns)` is called every evening. It returns a numpy array with one number for each share: which part of the money goes into it for the next day.

`returns` is a table with all days until now. Each row is a day, the oldest one first, and each column is a share. 0.01 means that the share has risen by 1 percent. At the first call, there are already 60 days.

# The rules for the weights

- All absolute values together must not be larger than 1. You do not have to invest everything.
- A negative weight means that you have sold the share. You win when it falls.

# How the shares move

- All shares follow the market, some more and some less. There are calm times and wild times in the market.
- Some shares are much riskier than others.
- Each share also has a trend of its own. It is weak, much weaker than the random movement, and it changes slowly over months.

# Costs

Every change of the weights costs 0.1 percent of the sum of all absolute changes. The change from one day to the next is compared with your last weights.

# The result

Your profit in percent minus your largest loss from a peak in percent. Both are simple sums of the daily results.

# Points

- 0 points: you do nothing.
- 100 points: a strategy that uses the trends, avoids the market, and trades slowly. You can get more.

If you simply buy all shares, you usually have fewer than 0 points.

# What I will ask

- Why is it dangerous to test 100 versions of a strategy on the same three years?
- The trends are weak. How can you still earn money with them?
