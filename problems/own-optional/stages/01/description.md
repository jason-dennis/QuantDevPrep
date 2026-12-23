# The story

A function searches for something and does not find it. What should it return? A special number such as -1 is dangerous, because somebody will calculate with it. An optional value says it clearly: here is a value, or there is none.

# What to build

Write the class template `Optional<T>`. We call it a box.

- `Optional()` creates an empty box.
- `Optional(value)` creates a box with a copy of the value, or moves the value into it. It is not `explicit`, so `Optional<int> x = 5;` works.
- `has_value()` and `if (box)` tell whether there is a value.
- `*box` and `box->member` give access to the value. The box is not empty then.
- `value()` also gives access, but throws `std::bad_optional_access` if the box is empty.
- `value_or(other)` returns a copy of the value. If the box is empty, it returns `other`, converted to `T`.
- `emplace(args...)` destroys the old value, if there is one, creates a new one with these arguments directly inside of the box, and returns a reference to it.
- `reset()` destroys the value, if there is one.

Access works for a `const` box too, and then the value is `const`.

# The rules

- You may not use `std::optional`. Only its exception `std::bad_optional_access` from `<optional>` is allowed.
- The value is stored inside of the box. The class never asks for memory.
- An empty box has not created any `T`. So `T` does not need a default constructor.
- Every value is destroyed exactly once.
- If the constructor of `T` throws in `emplace`, the box is empty after that.
- Copying and moving a box comes in the next stage and is forbidden for now.

# Example

```
Optional<std::string> name;
name.has_value()            -> false
name.value_or("nobody")     -> "nobody"
name.emplace(3, 'x');
*name                       -> "xxx"
name->size()                -> 3
name.reset();
name.value()                -> throws
```

# What I will ask

- How large is an `Optional<double>`, and why?
- Why is a data member `T value;` not a solution?
