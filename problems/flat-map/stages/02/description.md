# The story

Orders are executed or cancelled, and then they have to go. You cannot simply make their cell empty: a search that has to go past this cell would stop too early and miss other entries. Many programs put a special mark in the cell: "deleted, please go on". But our map runs the whole day. After millions of orders, there are marks everywhere, and every search becomes slow.

# What to build

- `bool erase(std::uint64_t key)` removes the entry with this key. It returns `true`, or `false` if the key is not there.

# The rules

- After `erase`, the array looks as if every search still works without any mark. So the entries behind the removed one may have to move.
- There can be any number of `insert` and `erase` calls. The map must be as fast after a billion of them as at the beginning.
- `erase` takes constant time on average and never asks for memory.
- An address from `find` is now valid until the next `insert` or `erase`.
- The other methods do not change. After `erase`, there is room for one more entry again.

# Example

Four keys are in the cells 3 to 6. In brackets is the cell where the search for this key begins.

```
cell      3      4      5      6      7
          A(3)   B(3)   C(5)   D(4)   empty
erase(A)
          B(3)   D(4)   C(5)   empty  empty
```

B moves to cell 3. C must not move to cell 4, because its search begins at cell 5 and would never look there. D can move to cell 4.

# What I will ask

- When is a mark better than moving entries?
- Somebody wants to go through the whole map and remove some entries on the way. What is difficult about that?
