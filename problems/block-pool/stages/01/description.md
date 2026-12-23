# The story

A trading program creates and destroys objects all the time. Usually `new` is fast, but sometimes it has to ask the operating system, and then an order leaves too late. A pool solves this: it gets all its memory once, at the start of the program. After that, taking and returning a block are only a few instructions.

# What to build

Write the class `BlockPool`.

- `BlockPool(block_size, block_count)` creates a pool with `block_count` blocks. Each of them has at least `block_size` bytes that can be used. `block_size` is at least 1, and `block_count` can be 0.
- `allocate()` returns the address of a free block. If no block is free, it returns `nullptr`.
- `deallocate(block)` returns a block to the pool. `block` is an address that `allocate` of the same pool returned and that is in use right now, or `nullptr`. For `nullptr`, nothing happens.
- `free_count()` returns how many blocks are free now.

# The rules

- `allocate` and `deallocate` take constant time and never ask for memory. Only the constructor does, with exactly one call of `operator new`.
- The constructor takes constant time too. It must not walk through all blocks. So a pool with a billion bytes can be created quickly.
- The blocks do not overlap. The user can write all `block_size` bytes of a block, and the pool never changes a block that is in use.
- Each block is aligned like `std::max_align_t`, so that every ordinary type can be stored in it.
- The block that was returned last is used first. It is probably still in the cache of the processor.
- A pool cannot be copied. The destructor returns all the memory, no matter which blocks are in use.
- Only one thread uses a pool.

# Example

```
BlockPool pool(24, 2);
void* a = pool.allocate();
void* b = pool.allocate();
pool.allocate()      -> nullptr
pool.deallocate(a);
pool.free_count()    -> 1
pool.allocate()      -> the same address as a
```

# What I will ask

- Where do you remember which blocks are free, without any additional memory?
- What happens if somebody returns the same block twice? How could you detect that in a debug build?
