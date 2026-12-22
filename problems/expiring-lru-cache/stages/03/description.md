One entry is a single number, and another one is a document of 5 MB. Counting entries is no longer a good way to limit memory. Now every entry has a weight, and the cache limits the total weight.

# What to build

Add a third constructor and one method. Everything else stays.

```
Cache(std::size_t capacity,
      std::function<std::int64_t()> clock,
      std::function<std::size_t(const K&,
                                const V&)> weigher)
std::size_t weight()
```

- `weigher` is a function that returns the weight of an entry, for example its size in bytes. The weight can be 0.
- `capacity` is now the largest total weight, not the largest number of entries.
- `weight()` is the total weight of all entries that have not expired.
- With the constructors from stages 1 and 2 there is no weigher. Then every entry weighs 1, so these caches work as before.

# What put() does now

- Expired entries do not count, as before.
- If the key already exists, its old entry is removed first. So its weight does not count any more.
- If the new entry alone is heavier than `capacity`, it is not stored. All other entries stay. The old entry under this key is gone all the same, because its value is outdated.
- Otherwise the least recently used entries are removed, one after the other, until the new entry fits. Then it is stored. If it fits immediately, nothing is removed.

Call the weigher exactly once in every `put`, and never in another method. It can be slow, so remember its answer.

# Example

The weight of an entry is the length of its text, and the capacity is 10:

```
c.put(1, "aaa");
c.put(2, "bbb");
c.put(3, "ccc");
c.weight()  -> 9
// weighs 6, so 1 and 2 have to go
c.put(4, "dddddd");
c.weight()  -> 9
c.get(3)    -> "ccc"
// weighs 12, more than the whole cache
c.put(3, "eleven chars");
// the old value is outdated
c.get(3)    -> nullopt
// the other entry stays
c.get(4)    -> "dddddd"
```
