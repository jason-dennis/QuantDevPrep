# The story

Two things are still missing. An array must be deleted with `delete[]`, everything else is undefined behavior. And a function that creates different shapes should return a pointer to the base class `Shape`.

# What to build

First, arrays:

- `UniquePtr<T[]>` owns an array that was created with `new T[n]`. It has `operator[]` instead of `*` and `->`. Everything else is as before. It has no constructor with an own deleter.
- `DefaultDelete<T[]>` calls `delete[]`.
- `make_unique_ptr<T[]>(count)` creates an array with `count` elements. All of them begin with their default value, so numbers begin with 0.

Second, conversions:

- A `UniquePtr<Derived>` can be moved into a `UniquePtr<Base>`, with the constructor and with the assignment. It works without a cast.

# When is a conversion allowed?

- A `U*` can be converted to a `T*`, and the deleter of the source can be used to create the deleter of the target. For the assignment, it must be possible to assign it.
- For all other types, `std::is_convertible_v` and `std::is_assignable_v` must be `false`. So the conditions belong into a `requires`.
- An array of `Derived` can never become an array of `Base`, and a pointer to a single object never becomes a pointer to an array or the other way round.
- `DefaultDelete<Derived>` can be converted to `DefaultDelete<Base>`.

# Example

```
UniquePtr<Shape> s = make_unique_ptr<Circle>(5);
s->area()                  // the one of Circle

auto numbers = make_unique_ptr<int[]>(4);
numbers[3]                 -> 0
```

# What I will ask

- What does `Shape` need so that `s` is deleted correctly? What happens without it?
- Why would it be dangerous to treat an array of `Circle` as an array of `Shape`?
