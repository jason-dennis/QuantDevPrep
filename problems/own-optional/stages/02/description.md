# The story

A box without copies is not useful for much. We want to return it from functions, store it in a `std::vector` and assign it. The assignment is the interesting part: both boxes can be full or empty, so there are four cases, and each of them needs something else.

# What to build

- The copy constructor and the move constructor. The new box is full if the other one is full, and its value is created from the other value.
- The copy assignment and the move assignment.
- `operator==`. Two boxes are equal if both are empty, or if both are full and their values are equal.

# The four cases of an assignment

- Both are full: the existing value is assigned. It is not destroyed and created again.
- Only the other one is full: a new value is created.
- Only this one is full: its value is destroyed.
- Both are empty: nothing happens.

# The rules

- After moving, the source is still full if it was full before. Its value was moved, as for every other object. The class does not empty it. This is the same as in the standard library.
- The move constructor is `noexcept` exactly if moving a `T` is. The move assignment is `noexcept` exactly if both the move constructor and the move assignment of `T` are.
- Assigning a box to itself changes nothing, if this is true for `T`.
- If creating a value throws, the box is empty after that. If assigning a value throws, the box stays full.
- `box = 5;` works too.

# Example

```
Optional<std::string> a = std::string("hi"), b;
b = a;                    // creates
b = std::string("yo");    // assigns
a == b                    -> false
a = Optional<std::string>();
a.has_value()             -> false
```

# What I will ask

- Why does it make a difference whether a value is assigned or destroyed and created again? Think about a `std::vector`.
- `Optional<Optional<int>>` is possible. How many states does it have?
