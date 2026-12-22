Exactly one thread pushes and exactly one thread pops. They can be two different threads.

# What I need

- `SpscQueue(capacity)` with room for exactly `capacity` elements. It does not have to be a power of two. Capacity 0 throws `std::invalid_argument`.
- `try_push(std::move(value))` returns `false` if the queue is full. In that case, the value has not been touched and the caller can try again.
- `try_pop()` returns the oldest element or `nullopt`.
- Neither function ever waits, takes a lock or allocates memory.
- `T` can be moved and default-constructed. It may be a type that can only be moved.

# What I will ask

- Which memory order does every atomic operation need, and what goes wrong with a weaker one?
- How do you tell a full queue from an empty one?
- Why should the two counters not be next to each other in memory?
