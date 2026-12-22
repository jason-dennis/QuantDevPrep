The cache has room for a fixed number of entries. When it is full, the entry that nobody has used for the longest time has to go.

# What I need

- `put(key, value)` stores a value or replaces the old one.
- `get(key)` returns a copy of the value, or `nullopt`.
- Both count as "using" the entry.
- A new key in a full cache removes the least recently used entry. Replacing a value never removes another entry.
- `size()` is the number of entries. A cache with capacity 0 is allowed and stores nothing.
- Everything takes constant time on average.

# Example

```
Cache<std::string, int> c(2);
c.put("a", 1);  c.put("b", 2);
c.get("a");
c.put("c", 3);      // "b" has to go
```
