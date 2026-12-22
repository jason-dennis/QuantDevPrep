Finally, make it useful for sorted lists.

# What I need

- `insert(position, value)` puts a value before the element with this index. `position == size()` adds it at the end.
- `erase(position)` removes the element with this index and keeps the order.
- `v.insert(0, v[2])` works.
- `reserve(count)` makes the capacity at least `count` and never makes it smaller.
- `shrink_to_fit()` gives back memory. If the elements fit inside the object again, they move back there. Otherwise the capacity becomes the size.

Valid positions are the responsibility of the caller.
