# The story

One thread receives the best prices from the exchange: the price and the size for buying, and the same for selling. Many strategies run in other threads and need these four numbers. With a mutex, the thread that receives the prices has to wait whenever a strategy is reading. That is exactly the wrong thread to stop.

# What to build

Write the class template `LatestValue<T>`. It holds one value of the type `T`.

- `LatestValue(first)` stores the first value.
- `store(value)` replaces the value. Only one thread calls this method.
- `load()` returns a copy of the newest value. Any number of threads can call it at the same time.

`T` can always be copied byte by byte (`std::is_trivially_copyable`) and has a default constructor. It can be large, for example 200 bytes.

# The rules

- `store` never waits, no matter what the readers do. So there is no mutex and no loop that waits for a reader.
- `load` always returns a complete value, exactly as it was stored. It must never return a mix of two values.
- `load` may try again if the value has changed in the meantime.
- If a thread calls `load` two times, the second value is never older than the first one.
- What the writer did before `store` is visible to a thread that has loaded this value.
- There is no data race. ThreadSanitizer reports nothing.

# Example

```
struct Quote { long bid, bid_size, ask, ask_size; };

LatestValue<Quote> screen({100, 5, 101, 7});
screen.load().ask     -> 101
screen.store({102, 1, 103, 1});
screen.load().bid     -> 102
```

If the first thread stores `{1, 1, 1, 1}`, `{2, 2, 2, 2}` and so on, a reader always sees four equal numbers.

# What I will ask

- Which memory orders do you use, and what could go wrong with weaker ones?
- What happens if there are two writers?
- Why is this not a good solution if the writer never pauses?
