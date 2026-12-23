# The story

"All photos of the beach from 2021, but without the cat." This is a combination of three conditions. If we wrote a class for every possible combination, we would never finish. It is better if a combination is a filter too.

# What to build

Three more functions. They get other filters and own them from then on.

- `both(a, b)` matches if `a` and `b` match.
- `either(a, b)` matches if at least one of them matches.
- `negate(filter)` matches if `filter` does not match.

All of them return a `FilterPtr`. The result can be a part of another combination, as deep as you like.

# The rules

- Conditions can be expensive. `both` asks `a` first, and asks `b` only if `a` matches. `either` asks `a` first, and asks `b` only if `a` does not match.
- When a combination is destroyed, all its parts are destroyed too.
- `find_photos` does not change.
- The parameters are never null.

# Example

With the photos from stage 1:

```
auto f = both(taken_between(2021, 2021),
              negate(has_tag("cat")));
find_photos(photos, *f)      -> {"sea.jpg"}

auto g = either(has_tag("cat"),
                negate(larger_than(1000000)));
find_photos(photos, *g)      -> {"cat.jpg", "town.jpg"}
```

# What I will ask

- What is the name of this design pattern?
- One part is used in two different combinations. What do you have to change?
