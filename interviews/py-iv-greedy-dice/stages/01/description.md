# The story

A dice game: in your turn, you roll a die as often as you want. The points of all rolls are added. But if you roll a 1, your turn is over, and you get nothing for it. When do you stop?

Many people have a simple rule: I stop as soon as I have at least 15 points. Before we look for the best rule, we want to know what such a rule is worth.

# What to build

Write the function `value_of_limit(sides, limit)`.

- `sides` is the number of sides of the die, at least 2. All sides from 1 to `sides` are equally likely.
- `limit`: you roll as long as you have fewer than `limit` points, and then you stop.

It returns the points that you get on average in one turn. Calculate the exact value, and do not simulate the game.

# The rules

- If `limit` is 0, you never roll, and the value is 0.
- `limit` can be up to 100,000. So a recursion is too deep, and trying all possible games takes forever.

# Example

```
value_of_limit(6, 1)    -> 3.333...    one roll: (0 + 2 + 3 + 4 + 5 + 6) / 6
value_of_limit(2, 3)    -> 1.0         you need two rolls, and both must be a 2: 4 / 4
```

# What I will ask

- How could you check your result with a simulation? How many games do you need for two correct digits?
