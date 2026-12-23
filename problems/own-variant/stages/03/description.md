# The story

Most programs with a variant look like this: if it is an order, do this, else if it is a trade, do that. Next month, there is a new kind of message, and somebody forgets one of these places. With `visit`, the compiler finds every place that was forgotten.

# What to build

- `visit(function, variant)` calls `function` with the value that is inside, in its real type, and returns the result.
- `Overloaded` is a small class that puts several lambdas into one function object. It is created like this: `Overloaded{lambda1, lambda2}`. When it is called, the normal rules for overloading choose the right one.

# The rules

- `function` can be called with every type of the variant. If one is missing, the program does not compile. This happens automatically if you do it right.
- For a normal variant, `function` gets a `T&` and can change the value. For a `const` variant, it gets a `const T&`.
- The result type is the common type of all possible results (`std::common_type_t`). For example, if one lambda returns `int` and another one `double`, the result is a `double`. All can also return `void`.
- The time does not depend on the number of types. So no long chain of comparisons: use a table with function pointers.
- The value is not copied.

# Example

```
Variant<int, std::string> v(std::string("four"));

visit(Overloaded{
          [](int i) { return i; },
          [](const std::string& s) {
              return static_cast<int>(s.size());
          }},
      v)                                  -> 4

visit([](auto& x) { x += x; }, v);
get<std::string>(v)                       -> "fourfour"
```

# What I will ask

- When would you use a variant, and when a base class with virtual functions?
- How would you support `visit` with two variants at the same time?
