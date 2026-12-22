A network card delivers packets in groups. Telling the other thread about every single packet is a waste of time. So the queue learns to move several elements with one call.

# What to build

```
// producer thread
std::size_t push_some(std::span<T> values)
// consumer thread
std::size_t pop_some(std::span<T> out)
```

- `push_some(values)` moves elements from `values` into the queue, starting with the first one, until all are in or the queue is full. It returns how many elements it has moved. The remaining values have not been touched.
- `pop_some(out)` moves the oldest elements out of the queue into `out`, starting at `out[0]`, until `out` is full or the queue is empty. It returns how many elements it has moved.
- Both return 0 if nothing can be moved, also for an empty span.

# The rules

- The order stays the same: `values[0]` goes in first, and `out[0]` is the oldest element.
- One call tells the other thread about all of its elements at once, with a single atomic store. Do not call `try_push` or `try_pop` in a loop.
- The functions can be mixed freely with `try_push` and `try_pop`. The rules of stage 1 hold here too: no waiting, no lock, no new memory.

# Example

The queue has a capacity of 4, and `in` contains 1, 2, 3, 4, 5, 6:

```
// 5 and 6 do not fit and stay in `in`
push_some(in)                -> 4
// the queue is full
push_some(in)                -> 0
// out is 1, 2, 3
pop_some(out), 3 places      -> 3
push_some(the last 2 of in)  -> 2
// out is 4, 5, 6
pop_some(out), 3 places      -> 3
pop_some(out), 3 places      -> 0
```
