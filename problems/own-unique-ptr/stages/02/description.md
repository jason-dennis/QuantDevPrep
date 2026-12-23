# The story

Not everything is deleted with `delete`. A file is closed with `fclose`, and other libraries have their own functions. The pointer should be able to handle all of them. But most users only need `delete`, and they should not pay for this, not even one byte.

# What changes

The class gets a second template parameter: `UniquePtr<T, Deleter = DefaultDelete<T>>`. A deleter is a function object that gets a `T*`.

- `DefaultDelete<T>` is a new class template. It calls `delete`.
- `UniquePtr(object, deleter)` takes over the object and uses this deleter.
- `get_deleter()` returns a reference to the deleter that is stored inside.
- `make_unique_ptr<T>(args...)` creates an object with `new T(args...)` and returns it in a `UniquePtr<T>`. The arguments are forwarded perfectly.

# The rules

- Wherever the class called `delete` before, it now calls the deleter. The deleter is never called for `nullptr`.
- `release` does not call the deleter.
- Moving also moves the deleter. In the assignment, the old object is deleted with the old deleter.
- If the deleter has no data members, the pointer is still exactly as large as a normal pointer. This is true for `DefaultDelete` and also for every other empty class.
- A deleter can have a state, for example a counter. It can also be a function pointer.
- Everything from stage 1 is still true.

# Example

```
struct Close {
    void operator()(std::FILE* f) const { std::fclose(f); }
};
UniquePtr<std::FILE, Close> file(std::fopen("x", "r"));
sizeof(file)                     -> sizeof(void*)

auto p = make_unique_ptr<std::string>(3, 'x');
*p                               -> "xxx"
```

# What I will ask

- How did you avoid that an empty deleter needs space? Which older trick does the same?
- Why is `make_unique_ptr<T>(...)` better than `UniquePtr<T>(new T(...))`?
