# The story

Our pointers are now used by many threads. Each thread has its own copy, but all copies use the same counter. And there is something else: for each object, we ask for memory twice, once for the object and once for the counter. This is slow, and the two are far away from each other.

# What to build

- Different threads can copy, move, destroy and lock different pointers to the same object at the same time.
- `make_shared_ptr<T>(args...)` creates the object and the counter with one single request for memory. The arguments are forwarded perfectly to the constructor of `T`.

# The rules for threads

- Each thread uses its own `SharedPtr` or `WeakPtr` object. Two threads never change the same pointer at the same time.
- The object is deleted exactly once, by the thread that removes the last owner. Everything that other threads did with the object before they gave up their pointer is finished and visible then.
- `lock()` either returns a real owner or an empty pointer. It can never bring back an object that is already being deleted.
- No mutex.

# The rules for `make_shared_ptr`

- The destructor of the object is called when the last owner is gone, as before. The memory itself can be returned later, when the last watcher is gone.
- The object is aligned correctly for its type. `alignof(T)` can be larger than usual.
- If the constructor of `T` throws, nothing leaks.

# Example

```
auto p = make_shared_ptr<std::string>(3, 'x');
*p                   -> "xxx"
p.use_count()        -> 1
```

# What I will ask

- Which memory orders do you use for adding and for removing an owner? Why are they different?
- What is the disadvantage of `make_shared_ptr` for a very large object with a `WeakPtr` that lives long?
