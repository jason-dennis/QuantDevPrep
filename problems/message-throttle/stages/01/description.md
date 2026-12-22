The rule of the exchange: in any window of the given length, there are at most `limit` messages.

# What I need

- `Throttle(limit, window)` throws `std::invalid_argument` if the limit is 0 or the window is not positive.
- `allow(now)` returns `true` if a message may be sent now, and remembers it. Otherwise it returns `false`. A rejected message is not sent, so it does not count.
- A message at time `t` no longer counts from `t + window` on.
- The times never go backwards.

# Example

```
Throttle t(2, 1000);
t.allow(0)     -> true
t.allow(900)   -> true
t.allow(999)   -> false
t.allow(1000)  -> true
t.allow(1500)  -> false
t.allow(1900)  -> true
```

A counter that starts again every second is not correct. With a limit of 100, somebody could send 100 messages at the end of one second and 100 at the beginning of the next one. Please also keep `allow` fast: limits of 100,000 exist.
