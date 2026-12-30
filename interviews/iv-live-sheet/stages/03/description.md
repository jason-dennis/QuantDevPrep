# What is new

The sheet now has 100,000 cells. In one of them, each cell depends on the one before it. The program crashed again. And when the market opens, a thousand prices change at the same moment, and the listener is called far too often.

- `begin()` starts a group of changes. After it, `set_value` and `set_formula` do not call the listener.
- `commit()` ends the group. Now the listener is called for each cell whose value is different from its value at `begin()`, once and in the right order.

# The rules

- `begin` is never called twice without a `commit` between them.
- During a group, nobody calls `get`.
- `set_formula` must still find cycles during a group, also with the formulas from the same group.
- If a value changes and changes back within a group, nothing is reported for it.
- A chain of 100,000 cells must work.
- A change of one cell must not calculate cells that do not depend on it.

# Example

```
s.begin()
s.set_value("a", 2)
s.set_value("b", 3)
s.set_value("a", 1)
s.commit()       -> the listener is called with the last values only
```

# What I will ask

- Why did the program crash with a long chain, and how did you repair it?
