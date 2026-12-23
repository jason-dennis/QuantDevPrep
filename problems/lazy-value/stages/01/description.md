# The story

A program has a large table with exchange rates. To load it takes two seconds, but most users never need it. So we load it when somebody asks for the first time. After that, everybody gets the same table.

# What to build

Write the class template `LazyValue<T, Create>`. `T` is the type of the value. `Create` is the type of a function object that creates it.

- `LazyValue(create)` stores the function object. It does not call it.
- `get()` returns a reference to the value. If there is no value yet, it calls `create()` first and stores the result. After that, it always returns the same object.
- `is_created()` returns whether the value was already created.

# The rules

- `create` is called at most once if it succeeds.
- If `create` throws an exception, it goes on to the caller of `get`. There is still no value, and the next `get` tries again.
- The value is destroyed together with the `LazyValue`. If it was never created, nothing is destroyed.
- The class itself does not ask for memory. The value is stored inside of the object.
- `T` can be moved, but maybe not copied. It does not need a default constructor.
- A `LazyValue` can be neither copied nor moved.

# Example

```
int calls = 0;
auto create = [&] { ++calls; return std::string("table"); };
LazyValue<std::string, decltype(create)> table(create);
calls                 -> 0
table.get()           -> "table"
table.get()           -> "table"
calls                 -> 1
```

# What I will ask

- What is a singleton, and why do many people avoid it?
- How would you write this with a `static` variable inside of a function? What can this way not do?
