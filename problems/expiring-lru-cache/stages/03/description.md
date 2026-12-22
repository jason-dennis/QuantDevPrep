One entry is a single number, and another one is a document of 5 MB. Counting entries is no longer a good way to limit memory.

# What I need

```
Cache(std::size_t capacity, clock, std::function<std::size_t(const K&, const V&)> weigher)
std::size_t weight()
```

- `capacity` is now the largest total weight. Without a weigher, every entry weighs 1, so the older constructors behave as before.
- `put` removes the least recently used entries until the new one fits. If the key already exists, its old value does not count.
- An entry that is heavier than the whole cache is not stored. The other entries stay, but an old value under the same key is removed, because it is outdated.
- `weight()` is the total weight of the live entries.
- Ask the weigher once per `put` and remember the answer.
