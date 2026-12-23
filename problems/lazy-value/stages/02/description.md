# The story

The program now has many threads, and all of them need the table. If ten threads ask at the same moment, it must not be loaded ten times. And later, when it has been there for a long time, `get` is called millions of times per second. Then no thread should wait for another one.

# What changes

`get()` and `is_created()` can be called by any number of threads at the same time.

# The rules

- `create` never runs in two threads at the same time, and it succeeds only once.
- If one thread is creating the value, all other threads that call `get` wait. Then they get the same object.
- If `create` throws, only the thread that has called it gets the exception. One of the waiting threads tries next.
- Every thread that gets the value sees it completely, as it was after `create`.
- After the value was created, `get` uses no mutex and changes nothing. It only reads.
- `is_created()` never waits for `create`.
- You may not use `std::call_once` or a `static` variable. That would be the solution already.
- After `get`, the threads have to protect the value themselves if they change it.

# Example

```
8 threads call get() at the same time
create() takes 50 milliseconds
    -> create() is called once
    -> all 8 threads get the same address after about 50 ms
```

# What I will ask

- This technique is called "double-checked locking". For many years, it was impossible to write it correctly in C++. What was missing?
- What happens if `create` itself calls `get` of the same object?
