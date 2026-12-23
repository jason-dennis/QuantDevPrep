# The story

Sometimes nobody knows who will need an object the longest. A picture is shown in three windows, and it should be deleted when the last of them is closed. So all of them own it together, and somebody has to count.

# What to build

Write the class template `SharedPtr<T>`. In this stage, only one thread uses it.

- `SharedPtr()` creates an empty pointer.
- `SharedPtr(object)` takes over an object that was created with `new`. This constructor is `explicit`. If `object` is `nullptr`, the pointer is empty.
- A copy owns the same object as the original.
- After moving, the source is empty, and the number of owners is the same as before.
- When the last owner is destroyed, or gets another object, the object is deleted.
- `get()`, `*p`, `p->member` and `if (p)` work as for a normal pointer.
- `use_count()` returns how many pointers own the object now. For an empty pointer, it is 0.
- `reset()` makes the pointer empty.

# Base classes

- A `SharedPtr<Derived>` can be copied into a `SharedPtr<Base>`. Both own the same object and have the same count.
- `SharedPtr<Base>(new Derived)` is possible too.
- In both cases, the object is deleted correctly as a `Derived`, even if `Base` has no virtual destructor. So the pointer has to remember which type was created.

# The rules

- You may not use `std::shared_ptr`, `std::weak_ptr` or `std::unique_ptr`.
- Assigning a pointer to itself, or to another pointer to the same object, must not delete the object.
- If the memory for the counter cannot be allocated, the object is deleted, and the exception goes on.
- The move operations are `noexcept`.

# Example

```
SharedPtr<std::string> a(new std::string("hi"));
SharedPtr<std::string> b = a;
a.use_count()          -> 2
a.reset();
b.use_count()          -> 1
*b                     -> "hi"
```

# What I will ask

- Where is the counter? Why can it not be in the pointer itself?
- What happens if you create two `SharedPtr` out of the same raw address?
