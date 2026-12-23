# The story

A strategy won 0.05 percent per day on average. But this year had only 250 days. With 250 other days, the average would be different. How different? We cannot repeat the year. But there is a surprisingly simple trick: we draw 250 days out of the old year, with replacement, so that some days come several times and some not at all. This gives a new possible year. If we do that thousands of times, we see how much the result moves. This is called the bootstrap.

# What to build

- `interval(values, statistic, level=0.95, samples=2000, seed=0)` returns two floats, the lower and the upper end of a range.

The parameters are:

- `values`: a list, an array or a Series with n numbers, for example the results of each day.
- `statistic`: a function that gets an array with n numbers and returns one number, for example `np.mean`.
- `level`: how sure we want to be, between 0 and 1.
- `samples`: how many new years we draw.
- `seed`: the start value for `np.random.default_rng`.

# How it works

- For each of the `samples` new years, draw n values out of `values`, each one independently of the others and with the same probability. Calculate the statistic.
- Sort all results. For the level 0.95, the lower end is the value below which 2.5 percent of the results are, and the upper end is the value below which 97.5 percent are. Use `np.quantile` with its normal settings.

# The rules

- The same `seed` always gives the same result. Do not use the global random numbers of numpy.
- If `values` is empty, it raises `ValueError`.
- `values` does not change.
- The tests do not know in which order you draw your random numbers, so they compare the result with the theory and allow a small difference.

# Example

```
interval([5.0, 5.0, 5.0], np.mean)     -> (5.0, 5.0)

values = 1000 random numbers, mean 0, standard deviation 1
interval(values, np.mean)
    -> about mean - 0.062 to mean + 0.062
```

# What I will ask

- For the mean, there is a simple formula. Why do we need this method at all?
- For which statistics does it not work? Think about the maximum.
