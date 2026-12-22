# The story

This is a different game. You roll as often as you like, and all your results are added up. You can stop at any time and take the sum. But if you ever roll a 1, you lose everything, and the game is over with 0. How long do you dare to go on?

# What to build

- `risky_value(sides=6)` returns the average result of this game if you always decide in the best way, as a `float`. The die shows 1 to `sides`. It raises a `ValueError` if `sides` is smaller than 2. This is an exact calculation again, without random numbers.
- `play_risky(rolls, stop_at)` plays many games with given rolls and a simple plan: roll until the sum is at least `stop_at`. It returns a NumPy array with the result of each game.

The parameters of `play_risky`:

- `rolls`: a two-dimensional array of whole numbers. Each row is one game, and the numbers in it are the results of the die, from left to right. There is at least one column.
- `stop_at`: a whole number, at least 1. You stop as soon as the sum is equal to this number or larger.

# How play_risky works

For every row:

- Add up the results from left to right.
- If a roll is a 1, the result of the game is 0. The rolls after it do not matter.
- If the sum reaches `stop_at` before that, you stop, and the result is this sum. The rolls after it do not matter, also if one of them is a 1.
- If the row is over and nothing of this has happened, the result is the sum of the whole row.

# The rules

- 200,000 games with 60 rolls each take a few seconds at most. Do not use a loop over the games.
- `risky_value(100)` takes less than a second.

# Example

```
risky_value()  -> 8.141795

rolls             stop_at 10
6 5 1 4           11    stopped after two rolls
2 1 6 6            0    the second roll is a 1
3 3 3 1            0    the sum was only 9
2 3 2 2            9    no rolls left
```

# What I will ask

- When should you stop in the best plan, and why does it depend only on the current sum?
- You simulate 200,000 games, and the average is 8.12. Is your calculation wrong?
