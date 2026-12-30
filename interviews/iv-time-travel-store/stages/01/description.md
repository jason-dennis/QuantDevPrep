# The story

A program has settings, such as the largest order size. Last Tuesday, something went wrong, and now everybody asks: what was the setting at 10:15? A normal hash map only knows the value of today.

# What to build

Write the class `Store`. A time is a whole number and can also be negative.

- `set(key, value, time)`: from this time on, the key has this value.
- `erase(key, time)`: from this time on, the key has no value.
- `get(key, time)` returns the value that the key had at this time, or nothing.

# The rules

- A change at exactly the time that you ask for already counts.
- For each key, the time never becomes smaller from change to change. If two changes of a key have the same time, only the later call counts.
- `get` can ask for any time, also for one in the future.
- A key can have a million changes, so `get` must not look at all of them.

# Example

```
Store s;
s.set("limit", "10", 100)
s.set("limit", "20", 200)
s.erase("limit", 300)
s.get("limit", 99)     -> nothing
s.get("limit", 100)    -> "10"
s.get("limit", 250)    -> "20"
s.get("limit", 300)    -> nothing
```

# What I will ask

- What does your structure look like for one key? How long does `get` take?
