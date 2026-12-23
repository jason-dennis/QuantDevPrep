# The story

A simulation is never exact, and for a chance of 0.0001 it is almost useless. But this game is so simple that we can calculate the result.

Imagine that you know the chance for every number of coins. If you have m coins and bet b, your chance is `win` times the chance with m + b coins, plus (1 - `win`) times the chance with m - b coins. For 0 coins, the chance is 0, and for the goal, it is 1. This gives one equation for each number of coins.

# What to build

- `exact_chances(goal, win, plan)` returns a list of `goal` + 1 floats. The number at position m is the chance to reach the goal if you have m coins now.

The parameters mean the same as in stage 1, and wrong ones raise `ValueError` as well.

# The rules

- The results are exact except for rounding errors. No random numbers.
- `goal` is at most 1,000. This takes less than about 2 seconds.

# Example

```
exact_chances(4, 0.4, lambda m: 1)
    -> [0, 0.1231, 0.3077, 0.5846, 1]
exact_chances(4, 0.4, lambda m: min(m, 4 - m))
    -> [0, 0.16, 0.4, 0.64, 1]
```

If the game is bad for you, it is better to bet everything!

# What I will ask

- Your simulation from stage 1 and this function give different results. How do you find out which one is wrong?
- What would you do with a million coins, if the bet is always 1?
