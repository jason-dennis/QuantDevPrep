Write the class template `SpscQueue<T>`, a queue with a fixed size between two threads. SPSC means "single producer, single consumer": exactly one thread puts elements in, the producer, and exactly one thread takes them out, the consumer. Both work at the same time.

Because there is only one of each, the queue works without a lock.

# What to build

- `SpscQueue(capacity)` creates an empty queue with room for exactly `capacity` elements. This can be any number, not only a power of two. A capacity of 0 throws `std::invalid_argument`.
- `try_push(std::move(value))` adds an element at the end and returns `true`. It returns `false` if the queue is full. Then `value` has not been touched, and the caller can try again with it. Only the producer calls it.
- `try_pop()` removes the oldest element and returns it. It returns `nullopt` if the queue is empty. Only the consumer calls it.
- `capacity()` returns the number that was given to the constructor, even if you use more memory inside.

# The rules

- Elements come out in the order in which they were put in.
- `try_push` and `try_pop` never wait for the other thread, never take a lock and never allocate memory. All memory is allocated in the constructor.
- `T` can be moved and has a default constructor. It may be a type that cannot be copied, such as `std::unique_ptr`.
- The queue does not keep a popped element alive. For example, if you pop a `std::shared_ptr`, no second copy of it stays inside.
- The queue is destroyed only when both threads have finished using it.

# Example

```
SpscQueue<int> q(2);
q.try_push(1)  -> true
q.try_push(2)  -> true
q.try_push(3)  -> false      // full
q.try_pop()    -> 1
q.try_push(3)  -> true
q.try_pop()    -> 2
q.try_pop()    -> 3
q.try_pop()    -> nullopt
```

# What I will ask

- Which memory order does every atomic operation need, and what goes wrong with a weaker one?
- How do you tell a full queue from an empty one?
- Why should the counters of the two threads not be next to each other in memory?
