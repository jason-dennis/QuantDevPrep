# The story

Blocks of raw bytes are inconvenient and dangerous. If somebody forgets to call the destructor or to return the block, we have a leak. We want real objects that clean up after themselves.

# What to build

A class template `ObjectPool<T>` that uses your `BlockPool`:

- `ObjectPool(count)` creates a pool with memory for `count` objects of the type `T`. No object is created yet.
- `create(args...)` creates a new object in a free block and passes all arguments to its constructor. It returns a `Pointer`. If no block is free, this pointer is empty.
- `Pointer` is a type inside the class: a `std::unique_ptr<T, ...>` with your own deleter. When it is destroyed, it destroys the object and returns the block to the pool.
- `free_count()` returns how many objects can still be created.

`BlockPool` stays as it is.

# The rules

- If the constructor of `T` throws an exception, the block is returned to the pool, and the exception goes on to the caller.
- Arguments are forwarded perfectly: something that can only be moved, such as a `std::unique_ptr`, works too.
- All pointers are destroyed before the pool.
- `create` and the deleter never ask for memory. `T` itself may do so.
- `alignof(T)` is never larger than `alignof(std::max_align_t)`. For other types, your class must not compile.

# Example

```
ObjectPool<std::string> pool(1);
{
    auto a = pool.create(3, 'x');
    *a                     -> "xxx"
    pool.free_count()      -> 0
    pool.create("full")    -> an empty pointer
}
pool.free_count()          -> 1
```

# What I will ask

- How large is your `Pointer`, and how could it be as small as a normal pointer?
- What would you have to change so that a pointer can live longer than the pool?
