The feed gets its own thread, and the strategy sleeps when there is nothing to do.

# What I need

- All methods can be called from any thread.
- `wait(std::chrono::milliseconds timeout)` returns the next update. If nothing is waiting, it sleeps until something arrives or the time is over. In the second case it returns `nullopt`.
- `close()` ends the stream. Later calls of `publish` and `publish_trade` do nothing. Updates that are already waiting can still be read. After that, `wait` returns `nullopt` immediately, even if it is already sleeping.

Waiting must not use the processor. A loop that asks again and again is not acceptable here.
