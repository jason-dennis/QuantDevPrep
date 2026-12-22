A network card delivers packets in groups. Telling the other thread about every single packet is a waste.

# What I need

- `push_some(std::span<T> values)` moves as many values as fit into the queue, starting with the first one. It returns how many. The others are not touched.
- `pop_some(std::span<T> out)` moves up to `out.size()` elements into `out` and returns how many.
- Each call makes all its elements visible with one single store.
- They can be mixed with `try_push` and `try_pop`.
