# The story

Now the prices come from several threads, and other threads read them. The first idea was one mutex around every method. It was fast to write, and the program stopped completely after ten minutes: a listener had called a method of the board.

# What changes

All methods can be called by any number of threads at the same time. Everything else stays the same.

# The rules

- There is no data race. ThreadSanitizer reports nothing.
- Listeners are called in the thread that has called `set`. While a listener is running, no lock of the board is held. So it may call every method, and it may also wait for another thread that uses the board.
- If two threads call `set` at the same time, the listeners can be called by both at the same time. The listeners have to protect their own data.
- After `unsubscribe` has returned, no new call of this listener begins. A call that has already begun in another thread may still be running. One moment is an exception: `set` may have checked just before that this listener is still there.
- When the function of a listener is destroyed, no lock is held either. Its destructor may use the board.
- For one thread alone, everything is exactly as in stage 2.

# Example

```
b.subscribe([&](const std::string&, int) {
    std::thread other([&] { b.set("B", b.price("A")); });
    other.join();
});                       // must not block forever
```

(The inner `set` calls the listener again, so a real program needs a condition here.)

# What I will ask

- Why is a `std::recursive_mutex` not a good solution?
- How would you guarantee that a listener is not running any more when `unsubscribe` returns? Which new danger does this create?
