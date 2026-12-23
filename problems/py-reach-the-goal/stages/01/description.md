# The story

You have some coins and want to reach a certain number. In each round, you bet some of your coins. With the probability `win`, you win as many as you have bet. Otherwise, you lose them. The game ends when you have reached the goal or lost everything.

Which plan is good? You could bet one coin at a time or everything at once. First, we just try it, thousands of times.

# What to build

- `simulate(money, goal, win, plan, games=10_000, seed=0)` returns two floats: the share of games in which you reach the goal, and the standard error of this share.

The parameters are:

- `money`: the coins that you have at the beginning, a whole number from 0 to `goal`.
- `goal`: the number of coins that you need, at least 1.
- `win`: the probability of winning one round, larger than 0 and smaller than 1.
- `plan`: a function that gets the number of coins that you have now, and returns how many you bet. It is only asked for 1 to `goal` - 1 coins, and it always gives the same answer for the same number.
- `games`: how many games you simulate, at least 1.
- `seed`: for `np.random.default_rng`.

# The rules

- A bet must be at least 1. It must not be larger than the coins that you have, and not larger than what is missing to the goal. Check this for all numbers of coins from 1 to `goal` - 1 before you begin. If a bet is wrong, raise `ValueError`.
- A wrong `goal` or `win` raises `ValueError` too.
- With 0 coins, the share is 0. If you already have `goal` coins, it is 1.
- If the share is p, the standard error is the square root of p * (1 - p) / `games`.
- 10,000 games with `goal=100` and a bet of 1 have millions of rounds. This should take less than about 2 seconds. So play all games at the same time, with one array for the coins.

# Example

```
simulate(50, 100, 0.5, lambda m: 1)
    -> about 0.5, standard error 0.005
simulate(1, 2, 0.7, lambda m: 1)
    -> about 0.7, standard error 0.0046
```

# What I will ask

- You want one more exact digit. How many games do you need?
- Two plans have the results 0.31 and 0.32. Is the second one better?
