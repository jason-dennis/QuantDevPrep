# The story

Now we do not want to judge a plan, we want the best one. And there is one more problem: the casino closes soon, and you have only a few rounds left. With 90 coins and one round left, you should bet 10. With 30 coins and one round left, you have lost anyway.

# What to build

- `best_plan(goal, win, rounds)` returns two lists with `goal` + 1 elements each. The first one has the best possible chances as floats: position m is the chance to reach the goal within at most `rounds` rounds if you have m coins now and always bet in the best way. The second one has the best bets for the next round as whole numbers.

# The rules

- In each round, you know how many coins you have and how many rounds are left. The best bet can depend on both.
- You can also bet 0. Then nothing changes, but the round is over.
- As before, you cannot bet more than you have or more than what is missing.
- If several bets are equally good, return the smallest one. Differences up to 1e-12 are only rounding errors.
- With 0 coins and with `goal` coins, the bet is 0. If `rounds` is 0, all bets are 0.
- A wrong `goal` or `win`, or a negative `rounds`, raises `ValueError`.
- `goal=200` and `rounds=200` take less than about 2 seconds.

# Example

```
best_plan(10, 0.4, 1)
    -> chances 0 0 0 0 0 0.4 0.4 0.4 0.4 0.4 1
       bets    0 0 0 0 0 5   4   3   2   1   0
best_plan(4, 0.4, 2)
    -> chances 0 0.16 0.4 0.64 1
       bets    0 1    0   1    0
```

In the first example, you need the goal in one round. With 4 coins or fewer, this is impossible, so every bet is equally bad.

In the second example, you have two rounds. With 2 coins, you can bet both of them now or in the next round. Both ways have the chance 0.4, so the answer is the smaller bet, 0.

# What I will ask

- For `win` larger than 0.5 and many rounds, how does the best plan look? Why is it so different?
- How many rounds do you need until more rounds do not help any more?
