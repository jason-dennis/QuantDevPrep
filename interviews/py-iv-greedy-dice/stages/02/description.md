# What is new

Now you want the best rule, for different dice. On some of them, more than one side is bad.

Write the function `best_turn(sides, bad=1)`. The sides from 1 to `bad` are bad, with `1 <= bad < sides`. It returns a tuple:

- the smallest number of points at which stopping is at least as good as rolling again
- the points that you get on average in one turn with this rule

# Example

```
best_turn(6)      -> (20, 8.1418...)
best_turn(6, 2)   -> (9, ...)
best_turn(2)      -> (2, 1.0)
```

With 20 points and a normal die, another roll wins 20/6 points on average, and loses 20 * 1/6. This is the same, so you stop.

# What I will ask

- You did not try all possible rules. Why is a limit always the best kind of rule in this game?
- You play for real money and may play only once. Would you use the same limit?
