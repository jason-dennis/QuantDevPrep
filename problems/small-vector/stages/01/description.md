Write the class template `SmallVector<T, N>`. It works like a small `std::vector<T>`, with one difference: up to `N` elements are stored inside the object itself, so no heap memory is needed. Only when there are more does it use the heap.

# Words used here

- Inline means that the elements are in memory inside the `SmallVector` object.
- The capacity is the number of elements that fit without new memory. At the beginning it is `N`.

# What to build

- `push_back(value)` adds an element at the end, once for a value that is copied and once for a value that is moved.
- `pop_back()` removes the last element. It is never called on an empty vector.
- `clear()` removes all elements.
- `operator[]`, `begin()`, `end()` and `size()` work as in `std::vector`. The elements always lie next to each other in memory.
- `capacity()` is the current capacity.
- `is_inline()` is `true` if the elements are stored inside the object, and `false` if they are on the heap.
- The destructor. The starter code does not have one yet.

Copying a `SmallVector` stays forbidden for now. It comes in the next stage.

# When does it grow?

- If there is no room for a new element, the capacity doubles: from `N` to `2 * N`, then to `4 * N`, and so on. All elements move to the new memory on the heap.
- `pop_back` and `clear` keep the capacity and the memory. A vector that is on the heap stays there, even when it is empty.

# The lifetime of the elements

- An element is created when it is added, not earlier. An empty vector has not created any `T`, and `T` may have no default constructor.
- Every element is destroyed exactly once: by `pop_back`, by `clear`, or by the destructor.
- `T` may be a type that can be moved but not copied, such as `std::unique_ptr`. Then only the `push_back` that moves is used.
- `T` may need a special alignment, for example `alignas(64)`. This must be correct inside the object and on the heap.

# Two difficult cases

- `v.push_back(v[0])` must work, also when the vector has to grow at this moment.
- Copying an element can throw an exception. If that happens in `push_back`, also while the vector is growing, the exception reaches the caller and the vector stays as it was: the same elements, the same size, still inline if it was inline. No memory is lost, and no element is left behind.

# Example

```
SmallVector<std::string, 2> v;
v.push_back("a");
v.push_back("b");
v.is_inline()  -> true
v.capacity()   -> 2
v.push_back("c");
v.is_inline()  -> false
v.capacity()   -> 4
v.size()       -> 3
```
