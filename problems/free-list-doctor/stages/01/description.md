# The story

Our program has a memory pool. It is a large piece of memory that is divided into blocks of the same size. The blocks that nobody uses form a linked list, the free list. Each block contains a pointer to the next one, see `Block` in `block.h`:

- `next` points to the next free block. For the last block, it is `nullptr`.

If a program gives the same block back twice, the list is damaged. Then some block points back to a block that is already in the list, and the list runs in a circle. The next search for a free block never ends.

# What to build

- `has_circle(head)` finds out whether the list runs in a circle. `head` is a pointer to the first block. It returns `true` if you could follow the links forever, and `false` if you reach a `nullptr` at some point. For an empty list, `head` is `nullptr`, and the result is `false`.

# The rules

- Do not change any block, not even for a moment. Other threads could be reading the list.
- Do not allocate memory, and do not use a container such as `std::set`.
- The time is proportional to the number of blocks. A list can have millions of them, so a recursive function is not possible.
- In this stage, every link is either `nullptr` or points to a real block.
- The circle can begin anywhere. A block can also point to itself.

# Example

```
A -> B -> C -> nullptr      has_circle(A) -> false
A -> B -> C -> B            has_circle(A) -> true
A -> A                      has_circle(A) -> true
```

# What I will ask

- Why does your method always find the circle? How many steps does it need at most?
- What would be easier if you could use more memory, or if you could change the blocks?
