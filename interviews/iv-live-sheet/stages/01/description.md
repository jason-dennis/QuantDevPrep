# The story

A trader has a sheet with names and numbers. Some numbers are prices. Others are calculated: an index is 0.6 times one share plus 0.4 times another one. And a difference is 1 times the index minus 1 times its future. When a price changes, the trader wants to see the new numbers everywhere.

# What to build

Write the class `Sheet`. The struct `Part` is already there. It has a `factor` and the name of a `cell`.

- `set_value(cell, value)` gives a cell a fixed number.
- `set_formula(cell, parts)` makes a cell the sum of `factor * value of the other cell` over all parts. There is always at least one part.
- `get(cell)` returns the current value, or nothing if the cell has no value.

# The rules

- Both methods replace what the cell was before. So a formula can become a number and the other way round.
- A formula may use a cell that does not exist yet. As long as one part has no value, the formula has no value.
- A formula can use other formulas.
- In this stage, no formula depends on itself.

# Example

```
Sheet s;
s.set_formula("index", {{0.5, "a"}, {0.5, "b"}})
s.get("index")            -> nothing
s.set_value("a", 10)
s.set_value("b", 20)
s.get("index")            -> 15
s.set_value("a", 30)
s.get("index")            -> 25
```

# What I will ask

- Do you calculate when something changes, or when somebody asks? What is better, and when?
