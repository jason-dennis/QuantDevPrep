Some data is only valid for a while. An entry can now get a time to live.

# What I need

```
Cache(std::size_t capacity, std::function<std::int64_t()> clock)
void put(const K& key, V value, std::int64_t ttl)
```

- The clock returns milliseconds and never goes backwards. The tests use their own clock, so do not call `std::chrono` yourself.
- An entry that was stored at time `t` with a positive `ttl` is gone from time `t + ttl` on. `get` does not make it live longer.
- An expired entry behaves as if it had never been there: `get` does not find it, and `size` does not count it.
- In a full cache, an expired entry must go before any live entry, even if it was used a moment ago.
- `put` without a `ttl` means that the entry never expires, also if the old value of this key had a `ttl`.
- A cache that was created without a clock is only used without `ttl`.

A cache can have a million entries, so `put` must not look at all of them to find the expired ones.
