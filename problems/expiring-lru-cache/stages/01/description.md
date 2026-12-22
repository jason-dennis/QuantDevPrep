Write the class template `Cache<K, V>`. It stores values of type `V` under keys of type `K`, but only a limited number of them. A key with its value is called an entry.

When the cache is full and a new key arrives, the entry that has not been used for the longest time is removed. This is called LRU, "least recently used".

# What to build

- `Cache(capacity)` creates an empty cache. `capacity` is the largest number of entries it may hold. It can be 0. Then the cache never stores anything.
- `put(key, value)` stores the value under this key. If the key is already there, the new value replaces the old one.
- `get(key)` returns a copy of the value, or `nullopt` if the key is not in the cache.
- `size()` is the number of entries in the cache.

# What counts as "used"?

- A `put` uses the entry, for a new key and also for a key that was already there.
- A `get` that finds the entry uses it.
- A `get` that finds nothing changes nothing, and neither does `size`.

# When is an entry removed?

Only when `put` gets a new key and the cache is full. Then exactly one entry has to go: the one whose last use is the longest ago. Replacing the value of an existing key never removes another entry.

# Example

```
Cache<std::string, int> c(2);
c.put("a", 1);
c.put("b", 2);
// now "b" is the one that was not used for longest
c.get("a")  -> 1
// the cache is full, so "b" is removed
c.put("c", 3);
c.get("b")  -> nullopt
c.get("a")  -> 1
c.size()    -> 2
```

# Speed

`put`, `get` and `size` take constant time on average, however many entries there are.
