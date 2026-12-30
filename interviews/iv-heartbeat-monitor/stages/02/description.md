# What is new

A client with a bad connection gets more time, and an important one gets less.

- `set_timeout(client, timeout)` gives this client its own timeout. It counts from the last time that the client was heard, so the client may expire at once. It returns `false` if the client is unknown.
- `remove(client)` forgets a client that has said goodbye. It returns `false` if the client is unknown.
- `next_deadline()` returns the last moment at which nobody has expired yet, as a `std::optional<std::int64_t>`: the smallest sum of last time and timeout. Without clients, it returns nothing. The server uses it to sleep.

# The new order

`expired` now returns the clients sorted by their deadline, which is the last time plus the timeout. If it is the same, the smaller client number is first. This replaces the old rule for ties.

# The rules

- A client keeps its own timeout as long as it is known. After it has expired or was removed, it is forgotten completely. If it comes back, it has the normal timeout.

# Example

```
Monitor m(100);
m.heard(1, 0)
m.heard(2, 10)
m.set_timeout(1, 500)
m.next_deadline()   -> 110
m.expired(111)      -> 2
m.next_deadline()   -> 500
```

# What I will ask

- Why does your structure from stage 1 not work any more?
