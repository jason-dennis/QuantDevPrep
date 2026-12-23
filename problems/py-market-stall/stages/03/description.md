# The story

Which margin is the best one, and how much should you lean? With a small margin, many customers come, but you win little from each. We cannot calculate this easily, but we can simulate it. It is important that all rules see exactly the same days. Otherwise, one rule could look better only because it had more luck.

# What to build

- `compare_rules(rules, days=2000, steps=200, move=0.1, chance=0.5, patience=0.2, seed=0)` returns a DataFrame with one row for each rule, in the same order. A rule is a tuple `(margin, lean, limit)` with the same meaning as in stage 2. `limit` is always a number here.

# How a day is simulated

- The true price begins at 0. Between two steps, and also once after the last step, it changes by a random number from the normal distribution with the mean 0 and the standard deviation `move`.
- In each step, a seller comes with the probability `chance`. The seller accepts the true price minus a random number from the exponential distribution with the mean `patience`.
- In each step, independently of that, a buyer comes with the probability `chance`. The buyer pays the true price plus such a random number.
- What happens then is as in stage 2.
- At the end of the day, the wealth is the cash plus stock * the true price after the last change.

# The columns of the result

- `margin`, `lean`, `limit`: the rule.
- `mean` and `deviation`: the average and the standard deviation (`ddof=1`) of the wealth at the end, over all days.
- `loss`: the share of days on which the wealth at the end is smaller than 0.
- `largest_stock`: for each day, take the largest absolute stock after a step. This is the average of it over all days.

# The rules

- Every rule sees the same prices and the same customers. So if a rule comes twice in the list, both rows are identical.
- The same `seed` gives the same result. Use `np.random.default_rng`.
- Raise `ValueError` if `days` is smaller than 2 or `steps` is smaller than 1.
- 5 rules with 2,000 days and 200 steps take less than about 2 seconds. A loop over the steps is fine, but not a loop over the days.

# Example

```
compare_rules([(0.2, 0.0, 1000), (0.2, 0.02, 1000)])

margin  lean  limit   mean   deviation   loss   largest_stock
  0.2   0.00   1000   14.7     about 9    ...    about 10
  0.2   0.02   1000   about 14  much less  ...   much less
```

For the first rule, the average can be calculated: in each step, each side trades with the probability 0.5 * exp(-0.2 / 0.2) = 0.184, and wins 0.2. In 200 steps with two sides, this is 14.7.

# What I will ask

- Why does the first average not depend on `move`?
- Which rule would you choose, and which number would you use to decide?
