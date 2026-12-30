# What is new

Two players take turns. After a turn, its points are added to the player's total. A 1 ends the turn, and its points are lost, but not the total. Whoever first has at least `target` points in total wins. If your total and the points of this turn reach the target, you win at once.

If the other one has almost won, you should risk more. So the best rule now depends on both totals.

Write the class `Duel`.

- `Duel(target, sides=6)` prepares everything. Only the 1 is bad.
- `chance(mine, other, turn=0)` returns the chance to win for the player whose turn it is. `mine` and `other` are the totals, both smaller than `target`, and `turn` are the points in this turn until now. Both players always play perfectly.
- `should_roll(mine, other, turn)` says whether rolling again is better than stopping. If both are equally good, stop. The answer is `False` if you have already won.

# The rules

- At the beginning of a turn, you have to roll at least once. So `should_roll` with `turn` = 0 is `True`.
- The results must be exact up to 0.000001.
- `Duel(60)` must be ready within a few seconds.

# Example

```
duel = Duel(2, sides=2)
duel.chance(0, 0)          -> 0.6666...
duel.should_roll(0, 0, 2)  -> False
```

With this die, a 2 wins at once, and with a 1, it is the turn of the other one. So the chance is p = 1/2 + 1/2 * (1 - p).

# What I will ask

- What is difficult here that was not there in stage 2?
- How large is the advantage of the player who begins?
