# The story

At midnight, the restaurant closes. The waiters who wait for the next dish would wait forever, because no cook works any more. In a program, this is a frequent bug: it never ends, because one thread is still waiting. But the dishes that are already on the counter should still be served.

# What changes

- `void close()` closes the restaurant. It stays closed forever. Calling it again does nothing.
- `bool push(dish)` now returns `true` if the dish is on the counter. If the restaurant is closed, it returns `false`, and the dish is thrown away. This is also true for a cook who is already waiting for room when the restaurant closes.
- `std::optional<T> pop()` now returns the oldest dish as before, also when the restaurant is closed. If it is closed and the counter is empty, it returns `nullopt`. This is also true for a waiter who is already waiting.

# The rules

- After `close`, no thread waits in `push` or `pop`, neither the ones that were waiting nor new ones.
- After `close`, no new dish comes to the counter, even if there is room.
- No dish is lost: each one for which `push` returned `true` can still be taken.
- `close` can be called by any thread.

So a waiter can simply work like this, until `pop` returns nothing:

```
while (auto dish = pass.pop()) serve(*dish);
```

# Example

```
KitchenPass<int> pass(5);
pass.push(1)    -> true
pass.push(2)    -> true
pass.close();
pass.push(3)    -> false
pass.pop()      -> 1
pass.pop()      -> 2
pass.pop()      -> nullopt
```

# What I will ask

- The destructor runs while a thread is still waiting. Whose mistake is this?
- Sometimes you want to stop at once and throw away all dishes. How would you offer that?
