# What is new

The changes now come from several computers, and some arrive late. And people do not know the exact names of the settings any more.

- `set` and `erase` can now come with any time, also with one before the last change. A late change is put at its right place in the past. If there is already a change at exactly this time, the new call replaces it.
- `keys(prefix, time)` returns the names of all keys that begin with `prefix` and had a value at this time, in alphabetical order. An empty prefix means all keys.
- `history(key)` returns all changes of a key, sorted by time, as a vector of pairs: the time and a `std::optional<std::string>`. An erase has no value. For an unknown key, the vector is empty.

# The rules

- There can be 100,000 keys, and most of them do not begin with the prefix. `keys` must not look at all of them.

# Example

```
s.set("risk.max", "5", 100)
s.set("risk.min", "1", 200)
s.set("risk.max", "4", 50)       it is late
s.set("name", "x", 0)
s.get("risk.max", 60)     -> "4"
s.keys("risk.", 100)      -> "risk.max"
s.keys("risk.", 200)      -> "risk.max", "risk.min"
s.history("risk.max")     -> {50, "4"}, {100, "5"}
```

# What I will ask

- Would a sorted vector for each key still be good now? When yes, and when not?
