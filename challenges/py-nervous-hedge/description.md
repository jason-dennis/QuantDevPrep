# The story

You have sold an option on 100 shares. In 40 days, the buyer gets the difference between the price and 100, if the price is higher. If the price rises, this is expensive for you. So you buy some shares: what you lose with the option, you win with the shares. How many shares you need changes all the time, because the price changes. But every trade costs a fee.

# What to build

Write the class `Strategy`. A new object is created for each run.

- `Strategy(strike, volatility)` gets 100 and the volatility per year, 0.3.
- `hedge(prices, years_left, shares)` is called six times per day. It returns how many shares you want to have now.

The simulation tries 400 different futures at the same time. So `prices` and `shares` are numpy arrays with 400 numbers, one for each future. `prices` are the current prices, and `shares` is what you have now. `years_left` is the time until the end, in years with 252 days. Return an array with 400 numbers from -200 to 200.

# Delta

If the price rises by 1, the option for one share rises by about delta. For our option, delta is N(d1), where N is the distribution function of the normal distribution, and:

```
s  = volatility * sqrt(years_left)
d1 = log(price / strike) / s + s / 2
```

Interest is 0. With 100 * delta shares, small movements do not matter to you.

# The rules

- The fee is 0.2 percent of the value of everything that you buy or sell.
- The volatility is only right on average. Some days are calm, and some are wild.
- At the end, the shares are sold without a fee.

# The result

The average fees plus the uncertainty, with a minus. The uncertainty is the standard deviation of your final money over the 400 futures.

# Points

- 0 points: always have exactly 100 * delta shares.
- 100 points: a strategy that does not follow every small movement. You can get more.

# What I will ask

- When does delta change the fastest? What does this mean for your fees?
- You trade only when you are far away from delta. Do you then go to delta, or only a part of the way?
