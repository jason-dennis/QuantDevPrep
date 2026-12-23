# The story

With `new`, you get an object, and somebody has to call `delete` exactly once. If nobody does it, there is a leak. If two do it, the program crashes. A unique pointer solves this: it is the only owner of the object, and when the pointer is gone, the object is gone too.

# What to build

Write the class template `UniquePtr<T>`. It stores the address of one object that was created with `new`, or `nullptr`. We say that it is empty then.

- `UniquePtr()` creates an empty pointer.
- `UniquePtr(object)` takes over the object at this address. It must not happen by accident, so this constructor is `explicit`.
- The destructor deletes the object.
- `get()` returns the address.
- `*p` and `p->member` give access to the object. The pointer is not empty then.
- `if (p)` tests whether it is not empty.
- `release()` returns the address and makes the pointer empty. The object is not deleted. Now the caller is responsible.
- `reset(object = nullptr)` deletes the old object, if there is one, and takes over the new one.

# Copying and moving

- A unique pointer cannot be copied. The program must not compile then.
- Moving gives the object to the other pointer. After that, the source is empty. This is true for the constructor and for the assignment.
- The assignment first deletes the object that the target had before.
- Moving a pointer to itself changes nothing.
- Both move operations are `noexcept`.

# The rules

- You may not use `std::unique_ptr` or `std::shared_ptr`.
- A `UniquePtr<T>` is exactly as large as a normal pointer.
- `reset` stores the new address before it deletes the old object. The destructor of the old object may look at this pointer, and then it should see the new state.

# Example

```
UniquePtr<std::string> a(new std::string("hi"));
a->size()                         -> 2
UniquePtr<std::string> b = std::move(a);
bool(a)                           -> false
*b                                -> "hi"
b.reset(new std::string("yo"));   // "hi" is deleted
delete b.release();               // now it is our job
```

# What I will ask

- What does a `const UniquePtr<T>` protect, the pointer or the object?
- A function gets a `UniquePtr<T>` by value. What does this tell the caller?
