# The story

A parent owns its child, and the child has a pointer to its parent. If both are shared pointers, each of them keeps the other one alive forever. This is a leak. The child should only watch the parent: it can ask for it, but does not keep it alive.

# What to build

Write the class template `WeakPtr<T>`:

- `WeakPtr()` creates a pointer that watches nothing.
- `WeakPtr(shared)` watches the object of a `SharedPtr<T>`. It does not become an owner, so `use_count()` stays the same. This constructor is not `explicit`.
- It can be copied and moved like a `SharedPtr`.
- `expired()` returns `true` if the object is gone, or if it watches nothing.
- `lock()` returns a `SharedPtr<T>` that is a real owner. If the object is gone, the result is empty.

`SharedPtr` stays as it is.

# The rules

- The object is deleted as soon as the last owner is gone, no matter how many watchers there are.
- `expired()` and `lock()` must also work after that. So the counter has to live longer than the object. It is deleted when nobody needs it any more, neither an owner nor a watcher.
- While the destructor of the object is running, `expired()` is already `true`, and `lock()` returns an empty pointer.
- The move operations are `noexcept`.

# Example

```
WeakPtr<int> w;
{
    SharedPtr<int> a(new int(5));
    w = a;
    a.use_count()      -> 1
    *w.lock()          -> 5
    w.expired()        -> false
}
w.expired()            -> true
bool(w.lock())         -> false
```

# What I will ask

- Why is there no `operator*` for a `WeakPtr`?
- An object wants a `SharedPtr` to itself. How could this work?
