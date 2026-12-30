# What is new

Nobody wants to ask all the time. And yesterday, somebody wrote a formula that used itself, and the program crashed.

- `Sheet(listener)` gets a function. It is called as `listener(cell, value)` for each cell whose value has changed. `value` is a `std::optional<double>`, because a value can also disappear. `Sheet()` without a function still works. Its type is `std::function<void(const std::string&, std::optional<double>)>`.
- `set_formula` now returns a `bool`. If the cell would depend on itself, directly or through others, it returns `false` and changes nothing.

# The rules for the listener

- After each call of `set_value` or `set_formula`, each cell is reported at most once, with its final value. No value that is only true for a moment is ever reported.
- A cell whose value is the same as before is not reported.
- A cell is reported after all cells that it depends on.
- When the listener is called, the whole sheet is ready: `get` returns the new values for all cells.
- The listener changes nothing in the sheet.

# Example

```
s.set_value("a", 1)                                  -> a 1
s.set_formula("b", {{2, "a"}})                       -> b 2
s.set_formula("c", {{1, "a"}, {1, "b"}})             -> c 3
s.set_value("a", 10)                                 -> a 10, b 20, c 30
s.set_formula("a", {{1, "c"}})                       -> returns false
```

If you update c directly after a, c would be 12 for a moment. This is wrong.

# What I will ask

- In which order do you calculate the cells? What is the name of this order?
