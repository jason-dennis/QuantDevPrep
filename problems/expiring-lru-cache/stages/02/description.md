Some data is only valid for a while. An entry can now get a time to live, short `ttl`. When this time is over, the entry has expired.

# What to build

Add a constructor and a second version of `put`. The ones from stage 1 stay.

```
Cache(std::size_t capacity,
      std::function<std::int64_t()> clock)
void put(const K& key, V value, std::int64_t ttl)
```

- `clock` is a function that returns the current time in milliseconds. It never goes backwards. Always ask this function, and do not use `std::chrono` yourself: the tests bring their own clock, so that they do not have to wait.
- `ttl` is how long the entry is valid, in milliseconds. It is always positive.
- A cache that was created without a clock is only used without `ttl`.

# When does an entry expire?

- An entry that was stored at time `t` is valid as long as the clock shows less than `t + ttl`. At exactly `t + ttl` it has expired.
- `get` does not make it live longer.
- A new `put` for the same key replaces the value and also the lifetime. With `ttl`, the time starts again now. Without `ttl`, the entry never expires, even if the old one had a `ttl`.

# What happens to expired entries?

An expired entry behaves as if it had already been removed:

- `get` returns `nullopt` for it.
- `size` does not count it.
- It does not take up room. If a new key arrives, no valid entry may be removed as long as the valid entries leave a place free. This holds even if the expired entry was used a moment ago.

# Example

```
time 0:   Cache<std::string, int> c(2, clock);
          // never expires
          c.put("old", 1);
          // valid until 9, expired at 10
          c.put("short", 2, 10);
time 9:   c.get("short")  -> 2
time 10:  c.size()        -> 1
          // uses the place of "short"
          c.put("new", 3);
          c.get("old")    -> 1
          c.get("short")  -> nullopt
```

# Speed

A cache can have a million entries with different lifetimes. So no operation may look at all of them to find the expired ones. A time that grows with the logarithm of the number of entries is fine.
