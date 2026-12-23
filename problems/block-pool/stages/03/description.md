# The story

How many orders will we have at the same time? Nobody knows exactly. If the pool is too small, the program stops working on the busiest day of the year. So for some objects, we prefer a pool that can grow. This may take some time, but it happens only a few times.

# What to build

- `BlockPool(block_size, block_count, can_grow = false)` and `ObjectPool(count, can_grow = false)` get one more parameter. If `can_grow` is `false`, everything is as before.
- `capacity()` is a new method of `BlockPool`. It returns how many blocks the pool has at the moment, free ones and used ones.

# How the pool grows

If `allocate` is called while no block is free, and `can_grow` is `true`, the pool gets a new piece of memory with one more call of `operator new`. The number of new blocks is the same as `capacity()` before, so the pool doubles. If the capacity is 0, it gets 1 block.

# The rules

- Blocks that are in use never move. All their addresses stay valid.
- Returned blocks are still used first, the last one before the others. The pool only grows if there is really no free block, new or returned.
- Growing takes constant time. It does not walk through the new blocks.
- If `operator new` throws an exception, it goes on to the caller. The pool is not changed and can still be used.
- The pool never becomes smaller. The destructor returns all the memory.
- For the list of its pieces, the pool may use a `std::vector`, but only when it grows.

# Example

```
BlockPool pool(24, 2, true);
pool.allocate();
pool.allocate();
pool.capacity()       -> 2
pool.allocate();
pool.capacity()       -> 4
pool.free_count()     -> 1
```

# What I will ask

- Why can the pool not simply copy everything into a larger piece of memory, as `std::vector` does?
- After a very busy day, most of the memory is not used any more. Why is it difficult to return it?
