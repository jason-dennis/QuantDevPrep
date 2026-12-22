The feed and the strategy now run on different threads. When there is nothing to do, the strategy should sleep until the next update arrives.

# What to build

All methods, also the older ones, can now be called from any thread at the same time. There can be several feeds. Add two methods:

```
std::optional<Update> wait(
    std::chrono::milliseconds timeout)
void close()
```

`wait` returns the next update, just like `poll`, but it is ready to wait for it:

- If an update is waiting, it returns it immediately.
- If nothing is waiting, it sleeps until an update arrives, and returns that one.
- If nothing has arrived after `timeout`, it returns `nullopt`.

`close` ends the stream, for example at the end of the day:

- After `close`, calls of `publish` and `publish_trade` do nothing.
- Updates that were already waiting are not lost. `poll` and `wait` still return them, one by one.
- When nothing is left, `wait` returns `nullopt` immediately and does not sleep.
- A thread that is sleeping in `wait` while another thread calls `close` wakes up at once and returns `nullopt`.

`poll` never sleeps, as before.

# Example

```
Thread A                          Thread B
wait(5s)  ... sleeps
                                  publish(3, {1, 2})
          -> symbol 3, {1, 2}
wait(5s)  ... sleeps
                                  close()
          -> nullopt, before the 5s are over
```

# Not allowed

A sleeping thread must not use the processor. So do not write a loop that asks again and again, with or without short pauses.
