# The story

For every message from the exchange, we have to find the order with this number. That happens millions of times per second. `std::unordered_map` stores each entry in its own piece of memory, so almost every search has to wait for the main memory. It is much faster if all entries are next to each other in one array.

# How it works

The array has more cells than entries. The hash of a key says in which cell the search begins. If this cell is used by another key, we look at the next one, then at the next one, and so on. After the last cell, we go on with the first one. If we reach an empty cell, the key is not there. This is called linear probing.

# What is already there

`MixHash` calculates a good hash for a number. The map gets the hash as a template parameter, so tests can use another one.

# What to build

Write the class template `FlatMap<Hash>`. The keys are `std::uint64_t`, and the values are `std::uint32_t`.

- `FlatMap(max_entries)` creates an empty map for at most `max_entries` entries. It can be 0.
- `insert(key, value)` adds an entry and returns `true`. If the key is already there, or if the map already has `max_entries` entries, it returns `false` and changes nothing.
- `find(key)` returns the address of the value, or `nullptr` if the key is not there. The value can be changed through this address. The address is valid until the next `insert`.
- `size()` returns the number of entries.

# The rules

- Every number is a valid key, also 0 and the largest one.
- The whole memory is allocated in the constructor. After that, the map never asks for memory.
- `insert` and `find` take constant time on average, also when the map is full.
- With a bad hash, for example one that is always 0, the map is slow, but its results are still right.
- `Hash` is a class with a `const` call operator that gets the key and returns a `std::uint64_t`. Create an object of it when you need it.

# Example

```
FlatMap<> map(2);
map.insert(500, 7)    -> true
map.insert(500, 8)    -> false
*map.find(500)        -> 7
map.find(501)         -> nullptr
map.insert(0, 1)      -> true
map.insert(3, 1)      -> false    // full
```

# What I will ask

- How many cells do you use for each entry, and what happens if you use fewer?
- Why is it good if the number of cells is a power of two? When is it dangerous?
