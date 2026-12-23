# The story

For prices, the newest value is enough. But some readers need every single trade. One of them writes them to a disk and is sometimes slow. The writer still cannot wait for anybody. So we keep the last `N` messages. Whoever is too slow misses some of them, but they must know how many.

# What to build

Write the class template `Broadcast<T, N>`. `T` is as before, and `N` is at least 1.

- `publish(message)` sends a message to all readers. Only one thread calls this method. It never waits.

Every reader has an object of the class `Broadcast<T, N>::Reader`:

- `Reader(source)` creates a reader for a `const Broadcast&`. It begins with the next message that is published after this moment.
- `bool read(T& message)` writes the next message into `message` and returns `true`. If there is no new message yet, it returns `false` and changes nothing.
- `std::uint64_t lost() const` returns how many messages this reader has missed since its beginning.

# The rules

- Every reader gets all messages, in the order in which they were published, and none of them twice. Readers do not affect each other.
- If the next message of a reader has already been replaced by a newer one, the reader continues with the oldest message that is still there. The messages in between count as lost.
- So at every moment: messages that were read, plus lost ones, plus the ones that are still waiting, is the number of messages published since the reader was created.
- If nobody publishes at the moment, a slow reader can still read the last `N` messages.
- `read` returns only complete messages.
- Different readers are used by different threads, but each reader only by one.
- `publish` never asks for memory and does not know the readers.

# Example

`N` is 4.

```
Broadcast<int, 4> channel;
channel.publish(1);
Reader r(channel);
r.read(m)        -> false      // 1 was before
publish 2, 3
r.read(m)        -> true, 2
publish 4, 5, 6, 7, 8
r.read(m)        -> true, 5    // 3 and 4 are gone
r.lost()         -> 2
```

The channel keeps 5, 6, 7 and 8 at the end.

# What I will ask

- How does the reader notice that a message was replaced exactly while it was copying it?
- When would you use this, and when a queue with its own place for every reader?
