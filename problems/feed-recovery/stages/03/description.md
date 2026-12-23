# The story

The connection was down for a minute, and a million messages are missing. To ask for all of them would take far too long. For this case, the exchange regularly sends a snapshot: the complete state after a certain message. With a snapshot, we do not need the messages before it any more.

# What to build

- The constructor gets two more parameters: `FeedRecovery(on_message, wait, retry, max_waiting, on_snapshot)`. `max_waiting` is a `std::size_t`, the largest number of messages that we store because they came too early. Without it, there is no limit. `on_snapshot` is a function like `on_message`. Without it, snapshots are used, but nobody is told.
- `bool needs_snapshot() const` returns whether we have given up and need a snapshot.
- `bool snapshot(std::uint64_t last, const std::string& state)` is called when a snapshot comes in. `state` is the state after message number `last`. It returns whether the snapshot was used.

# When do we give up?

If a message has to be stored and there are now more than `max_waiting` stored messages, we give up during this call of `receive`:

- All stored messages are thrown away, including this one. All gaps are forgotten, so `missing()` and `requests()` return nothing.
- `needs_snapshot()` returns `true`. From now on, `receive` ignores everything.
- This only ends when a snapshot is used.

# What happens with a snapshot?

A snapshot is used if `last` is not smaller than the number of the next message that we would deliver. Otherwise it is too old: the result is `false`, and nothing happens. It does not matter whether we have given up or not.

If it is used:

- `on_snapshot(last, state)` is called.
- The next message that we deliver is `last + 1`. Everything up to `last` counts as received.
- Stored messages up to `last` are thrown away. After `on_snapshot`, all messages that directly follow and are already stored are delivered.
- The remaining gaps keep their times. A gap that is only partly covered by the snapshot becomes shorter.
- `needs_snapshot()` returns `false`.

After we have given up, we do not know anything about messages behind the snapshot. So if the next one that we receive is larger than `last + 1`, there is a new gap that begins at this moment.

# Example

`max_waiting` is 2.

```
receive(0, 1, "a")    delivers 1
receive(0, 3, "c")
receive(0, 5, "e")
receive(0, 6, "f")    three are stored: give up
needs_snapshot()      -> true
receive(1, 2, "b")    ignored
snapshot(0, "old")    -> false
snapshot(6, "state")  -> true, on_snapshot(6, "state")
receive(2, 7, "g")    delivers 7
```

# What I will ask

- While we wait for a snapshot, we ignore all messages. What do we lose, and what would be better?
- A strategy sees a snapshot. What does it have to do with everything that it knew before?
