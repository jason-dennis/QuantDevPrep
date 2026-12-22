# The story

"The list is broken" does not help anybody to find the bug. We want to know how large the damage is and where it begins. The first block of the circle is the one that was given back twice.

# What to build

Add one struct and one function. `has_circle` stays as it is.

```
struct ListReport {
    std::size_t blocks = 0;
    std::size_t circle_length = 0;
    const Block* circle_start = nullptr;
};

ListReport inspect(const Block* head);
```

- `inspect(head)` examines a list. `head` points to its first block, or it is `nullptr` for an empty list.
- `blocks` is the number of different blocks in the list. Each block counts once, also the ones in the circle.
- `circle_length` is the number of blocks in the circle. It is 0 if the list ends.
- `circle_start` is the first block in the circle that you reach from `head`. It is `nullptr` if the list ends.

# The rules

The same as in stage 1: no changes, no memory, linear time, and all links are `nullptr` or point to real blocks.

# Example

```
A -> B -> C -> D -> B
    blocks         4
    circle_length  3        // B, C, D
    circle_start   B

A -> B -> nullptr
    blocks         2
    circle_length  0
    circle_start   nullptr
```

# What I will ask

How do you find the start of the circle, and can you prove that your method is right?
