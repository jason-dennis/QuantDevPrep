# The story

The game becomes more serious: now you pay for every roll. And the player does not only want to know the value of the game. They want a simple list of instructions: after the first roll, keep a 5 or more, after the second roll, keep a 4 or more, and so on.

# What to build

- `game_value(rolls, sides=6, cost=0.0)` gets a third parameter. `cost` is the price of one roll in dollars. The result is the average win minus the average costs.
- `stop_limits(rolls, sides=6, cost=0.0)` returns a list of `rolls` whole numbers. The first number is for the situation after the first roll, the second one is for the situation after the second roll, and so on. Each number is the smallest result that you should keep.

Both raise a `ValueError` if `rolls` or `cost` is negative, or if `sides` is smaller than 1.

# The rules of the game

- You pay `cost` before each roll, also before the first one.
- You can leave the game before any roll. Before the first roll, you leave with 0. So `game_value` is never negative.
- After a roll, you either take the result and stop, or you pay again and roll again. The old result is gone then, as before.
- After the last roll, you take the result. Every result is better than nothing, so the last number in the list is always 1.

# When should you keep a result?

If the result is at least as large as the value of the game with the remaining rolls. If both are equal, you stop. Because of rounding errors, they count as equal if they differ by less than 1e-9.

The limits are calculated in the same way even if the game is so expensive that you should not start at all.

# Example

```
game_value(2, 6, 1.0)    -> 2.833333
stop_limits(3)           -> [5, 4, 1]
stop_limits(3, 6, 1.0)   -> [3, 3, 1]
game_value(5, 6, 4.0)    -> 0.0
```

- The second game, with a cost of 1: with one roll left, the game is worth 3.5 - 1 = 2.5. So after the first of two rolls, you keep 3 and more. The value is (2.5 + 2.5 + 3 + 4 + 5 + 6) / 6 - 1 = 2.83.
- The last game: one roll costs 4 but brings only 3.5 on average. You do not play.

# What I will ask

- With a cost of 1 and an unlimited number of rolls, when do you stop?
- Why do the costs that you have already paid not matter for the next decision?
