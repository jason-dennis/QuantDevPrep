# The story

You roll a die, and you get as many dollars as it shows. But if you do not like the result, you may roll again. The old result is gone then, and only the new one counts. You can do this a few times, and the last roll always counts. How much would you pay to play this game once?

# What to build

- `game_value(rolls, sides=6)` returns the average amount that you win if you always decide in the best way, as a `float`.

The parameters:

- `rolls`: how often you can roll at most. With 1, you roll once and have to take the result. With 0, there is no game, and the result is 0.
- `sides`: the number of sides of the die. It shows 1, 2, 3 and so on up to `sides`, and all of them are equally likely.

It raises a `ValueError` if `rolls` is negative or `sides` is smaller than 1.

# The rules of the game

- After each roll, you either stop and take the result, or you roll again.
- You see the result before you decide.
- After the last roll, you have to take the result.

# The rules for your code

- The result is exact, apart from rounding errors. Do not use random numbers.
- 10,000 rolls with a die with 100 sides take less than two seconds. Be careful with recursive functions.

# Example

```
game_value(1)  -> 3.5
game_value(2)  -> 4.25
game_value(3)  -> 4.666667
```

With two rolls, the second one is worth 3.5 on average. So after the first roll, you keep 4, 5 and 6, and you roll again after 1, 2 and 3. The value is (3.5 + 3.5 + 3.5 + 4 + 5 + 6) / 6 = 4.25.

# What I will ask

- What happens to the value if the number of rolls gets larger and larger?
- Can you find `game_value(2)` for a die with 20 sides in your head?
