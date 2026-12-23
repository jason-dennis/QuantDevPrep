# The story

Real programs often have several steps, and each of them can fail: read a text, turn it into a number, look up a customer with this number. With a normal optional, there is an `if` after each step. It would be nicer to write down only the steps.

# What to build

Three methods. Each of them gets a function.

- `transform(function)` calls `function` with the value and returns the result in a new box. If the box is empty, it returns an empty box, and `function` is not called. If `function` returns an `R`, the result is an `Optional<R>`.
- `and_then(function)` is for steps that can fail. Here, `function` returns a box itself, and this box is the result. If the box is empty, the result is an empty box of the same type.
- `or_else(function)` is for the other case. If the box is full, it returns this box. If it is empty, it calls `function` without a parameter and returns the box that this function returns.

# Which kind of reference?

- If the box is an rvalue, for example the result of a function or `std::move(box)`, the value is moved: `function` gets a `T&&`, and `or_else` moves the box.
- Otherwise, `function` gets a `const T&`, and the box does not change.
- So chains work with types that can only be moved, and nothing is copied without need.
- If `function` returns a reference or something `const`, the new box contains a normal value.

A pointer to a member, such as `&std::string::size`, works as a function too.

# Example

```
Optional<int> parse(const std::string& text);    // can fail
Optional<double> root(int x);                    // can fail

Optional<std::string>("16")
    .and_then(parse)
    .and_then(root)
    .transform([](double d) { return d + 1; })
    .value_or(0.0)                               -> 5
```

With `"abc"` instead of `"16"`, `parse` returns an empty box, the other functions are not called, and the result is 0.

# What I will ask

- What happens if you use `transform` where `and_then` would be right?
- With this style, you do not see any more which step has failed. What would you use then?
