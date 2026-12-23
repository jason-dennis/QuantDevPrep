# The story

On a normal day, there are 100,000 open orders. On a crazy day, there are ten times as many, and nobody wants to pay for so much memory all year. So the map has to grow. The usual way is to create a larger array and move all entries into it. But then one unlucky order has to wait until a million entries have been moved. In trading, that is the worst possible moment.

# What to build

- The class now has a default constructor instead of the one with `max_entries`: `FlatMap<> map;`. There is no limit any more.
- `insert` only returns `false` if the key is already there.
- `erase`, `find` and `size` do not change for the user.

# How it can grow without a pause

When the array is too full, create a new one that is larger, but keep the old one as well. From then on, every `insert` moves a few entries from the old array into the new one. While this goes on, an entry can be in either of them. When the old array is empty, delete it.

# The rules

- No single call of any method may call `Hash` more than 500 times, if the hash is good. This is how the tests check that you never move everything at once.
- To allocate and clear a new, empty array is allowed. For the memory, a fixed factor is enough: for `n` entries at the busiest moment, use at most 64 cells for each entry, or a few cells for a small map.
- The old array must be empty before the new one is too full. Think about how many entries you have to move with each `insert`.
- The map does not have to become smaller.
- All methods still take constant time on average.

# Example

```
FlatMap<> map;
for i from 0 to 999999:
    map.insert(i, 1)      // 500 calls of Hash or fewer, each time
map.size()                // 1000000
```

# What I will ask

- To clear a new array with 100 MB also takes time. What could you do about it?
- `erase` and `find` do not move entries in your solution, or do they? What are the consequences?
