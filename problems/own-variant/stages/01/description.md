# The story

A message from an exchange is either a new order, a cancelled order, or a trade. Each of them has different data. We could use a base class and `new` for every message, but we want to have them all in one array, without any memory from the heap. A variant has enough space for the largest type, and it remembers which one is inside.

# What to build

Write the class template `Variant<Types...>`. There is at least one type, all types are different, and none of them is a reference or `const`.

- `Variant()` creates a value of the first type with its default constructor.
- `Variant(value)` stores a value. Its type must be exactly one of the types. It is copied or moved. For all other types, `std::is_constructible_v` must be `false`.
- `index()` returns which type is inside now: 0 for the first one, 1 for the second one, and so on.
- `emplace<T>(args...)` destroys the old value, creates a `T` with these arguments inside of the variant and returns a reference to it.

And four functions outside of the class. `T` is always one of the types.

- `holds<T>(variant)` returns whether a `T` is inside.
- `get_if<T>(variant)` returns the address of the value, or `nullptr` if another type is inside.
- `get<T>(variant)` returns a reference to the value. If another type is inside, it throws `std::bad_variant_access`.
- `get_if` and `get` also work for a `const` variant. The result is `const` then.

# The rules

- You may not use `std::variant`. Only its exception `std::bad_variant_access` from `<variant>` is allowed.
- The class never asks for memory. The size is the largest type plus the index, rounded up for the alignment.
- Every type is aligned correctly.
- Every value is destroyed exactly once, with the destructor of its real type.
- In this stage, constructors do not throw in `emplace`.
- Copying and moving a variant comes in the next stage and is forbidden for now.

# Example

```
Variant<int, std::string> v;
v.index()                  -> 0
get<int>(v)                -> 0
v.emplace<std::string>("hi");
holds<std::string>(v)      -> true
get_if<int>(v)             -> nullptr
get<int>(v)                -> throws
```

# What I will ask

- How do you call the right destructor if the type is only known while the program is running?
- What are the differences to a normal `union`?
