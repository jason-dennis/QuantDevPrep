Finally, we want to change the vector in the middle, for example to keep a list sorted, and to control its memory.

# What to build

```
void insert(std::size_t position, T value)
void erase(std::size_t position)
void reserve(std::size_t count)
void shrink_to_fit()
```

`position` is an index that starts at 0, not an iterator as in `std::vector`.

- `insert(position, value)` adds the value so that it has this index afterwards. The element that was there and all elements after it move one place back. `position == size()` adds the value at the end. If there is no room, the capacity doubles, as in `push_back`.
- `erase(position)` removes the element with this index. All elements after it move one place forward, so the order stays the same. The capacity does not change.
- `reserve(count)` makes sure that `count` elements fit. If `count` is larger than the capacity, the capacity becomes exactly `count`, and the elements move to the heap. Otherwise nothing changes.
- `shrink_to_fit()` gives back memory that is not needed. If the vector is on the heap and at most `N` elements are left, they move back inside the object, and the capacity is `N` again. If there are more than `N`, the capacity becomes exactly `size()`. If the vector is inline, nothing changes.

# The rules

- Positions are always valid: at most `size()` for `insert`, and less than `size()` for `erase`.
- `v.insert(0, v[2])` must work: the new value may come from the same vector.
- `T` may be a type that can be moved but not copied.

# Example

```
SmallVector<std::string, 3> v;
v.insert(0, "c");    // c
v.insert(0, "a");    // a c
v.insert(1, "b");    // a b c
v.insert(3, "d");    // a b c d, heap, capacity 6
v.shrink_to_fit();   // capacity 4
v.erase(1);          // a c d
v.shrink_to_fit();
v.is_inline()  -> true
v.capacity()   -> 3
```
