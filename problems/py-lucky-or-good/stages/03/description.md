# The story

Somebody tested 100 strategies and shows you the best one. It looks great. But the best of 100 useless strategies looks great too! If you roll a die 100 times, you should not be proud of a 6.

So we ask a different question: if all strategies were useless, how often would the best one of them be at least as good as this one?

# What to build

- `luck_probability(returns, samples=2000, seed=0, block=1)` returns a Series with one number for each strategy. `returns` is a DataFrame: each row is a day, and each column is a strategy. There is no NaN.

# How it works

- The score of a strategy is its mean divided by its standard deviation, both over all days, with `ddof=0`. If the values of a column are all equal (the difference between the largest and the smallest one is at most 1e-12), its score is 0.
- Make all strategies useless: subtract from each column its own mean. Now none of them wins anything on average, but everything else is as before.
- Draw `samples` new years out of this useless table, with blocks as in stage 2. In each new year, the days are the same for all strategies. So you always draw complete rows.
- For each new year, calculate the score of all strategies and take the best one.
- The result for a strategy is (1 + number of new years in which the best useless score is at least as large as its real score) / (1 + samples).

A small number means that luck alone is not a good explanation.

# The rules

- The index of the result are the names of the columns, in the same order.
- If there are no days or no strategies, or if `block` does not fit, it raises `ValueError`.
- `returns` does not change.
- 500 days, 100 strategies and 2,000 new years take less than about 5 seconds.

# Example

```
500 days, 50 strategies without any real profit
    -> the best one has about 0.5, sometimes more, sometimes less
500 days, one strategy with mean 0.2 and deviation 1, 49 useless ones
    -> the good one has less than 0.01
```

# What I will ask

- Why do we have to draw complete rows and not each column for itself?
- A colleague tested 1,000 strategies, but shows you only 10. What happens to the result?
