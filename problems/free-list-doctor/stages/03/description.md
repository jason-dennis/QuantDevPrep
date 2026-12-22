# The story

The program has to keep running until the evening. So we repair the list and accept that some blocks are lost.

There is also a second kind of damage now. A program can write into a block after giving it back. Then the link in this block can be any number. If you follow such a link, the program crashes.

# What to build

```
enum class Damage { None, Circle, BadLink };

struct Repair {
    Damage damage = Damage::None;
    std::size_t kept = 0;
};

Repair repair(Block*& head, std::span<Block> pool);
```

- `repair(head, pool)` examines the list and cuts it at the first damage. `head` is the pointer to the first block, and the function can change it. `pool` is all the memory of the pool, as a list of blocks.
- `damage` says what was wrong: nothing, a circle, or a bad link.
- `kept` is the number of blocks in the list after the repair.

# What is a bad link?

A link is good if it is `nullptr`, or if it points exactly to the beginning of one of the blocks in `pool`. Every other link is bad: an address outside of the pool, or an address in the middle of a block. This also counts for `head` itself.

# The rules

- Follow the list from `head`. The first damage decides the result.
- For a bad link, the block that contains it becomes the last one, and its link is set to `nullptr`. If `head` itself is bad, `head` becomes `nullptr`, and `kept` is 0.
- For a circle, the last block before the list would repeat becomes the last one. Its link is set to `nullptr`.
- Only this one link is changed, or `head`. If there is no damage, nothing is changed.
- Never read memory outside of `pool`. So check every link before you use it.
- Do not allocate memory. The time is proportional to the size of the pool.
- A list without damage can contain every block of the pool. The pool can also be empty.

# Example

The pool has the blocks A, B, C and D.

```
A -> B -> C -> B        damage Circle,  kept 3
                        after that: A -> B -> C -> nullptr
A -> B -> (0x1)         damage BadLink, kept 2
                        after that: A -> B -> nullptr
D -> A -> nullptr       damage None,    kept 2
```

# What I will ask

- Which kinds of damage do you still not notice?
- How could the pool notice that a block is given back twice, at the moment when it happens?
