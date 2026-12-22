Now a `SmallVector` should behave like a normal value: it can be copied, moved and assigned.

# What to build

Replace the two deleted functions of the starter code and add the two for moving:

```
SmallVector(const SmallVector& other)
SmallVector(SmallVector&& other)
SmallVector& operator=(const SmallVector& other)
SmallVector& operator=(SmallVector&& other)
```

# Copying

- The copy has the same elements. After that, the two vectors are independent: changing one does not change the other.
- If copying an element throws an exception, the exception reaches the caller, and nothing leaks. In a copy assignment, the target also keeps its old elements.

# Moving

- If the source is on the heap, the target takes over its memory. The elements stay where they are: no element is moved or copied.
- If the source is inline, the elements are moved one by one.
- After the move, the source is empty and inline, and its capacity is `N`. It can be used again like a new vector.
- Both move functions are `noexcept` if the move constructor of `T` is `noexcept`.

# Assigning

- The old elements of the target are destroyed, and its old heap memory is given back.
- Target and source can each be inline or on the heap. All four combinations must work.
- Assigning a vector to itself changes nothing. This holds for copying and for moving.

# Example

```
// with "x", "y", "z", so it is on the heap
SmallVector<std::string, 2> a;
SmallVector<std::string, 2> b = std::move(a);
// b now uses the memory that belonged to a
b.size()       -> 3
a.size()       -> 0
a.is_inline()  -> true
// a can be used again
a.push_back("new");
```

# What I will ask

Why can the elements of an inline vector not be moved without touching each of them?
