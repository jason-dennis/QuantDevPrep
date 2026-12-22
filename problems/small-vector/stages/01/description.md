`SmallVector<T, N>` starts with room for `N` elements inside the object.

# What I need

- `push_back` for copies and moves, `pop_back`, `clear`, `operator[]`, `begin`, `end`, `size` and `capacity`.
- Up to `N` elements need no heap memory. `is_inline()` tells whether the elements are inside the object.
- The element `N + 1` moves everything to the heap. From then on, the capacity doubles whenever it is not enough.
- Elements are created only when they are added, and destroyed exactly once. An empty vector has not created any `T`, and `T` does not need a default constructor.
- `v.push_back(v[0])` works, also at the moment when the vector grows.
- `clear` and `pop_back` keep the memory. `pop_back` on an empty vector is the mistake of the caller.
- Copying comes in the next part and stays forbidden for now.

# Example

```
SmallVector<std::string, 2> v;
v.push_back("a"); v.push_back("b");   // is_inline() is true
v.push_back("c");                     // is_inline() is false, capacity() is 4
```
