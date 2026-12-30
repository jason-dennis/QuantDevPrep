# The story

A server has many clients. If a cable breaks, the server gets no message about it. The client is only silent. So every client sends a small message from time to time, a heartbeat. If the server hears nothing for too long, the client is probably dead.

# What to build

Write the class `Monitor`. All times are in milliseconds.

- `Monitor(timeout)` says how long a client may be silent.
- `heard(client, now)` is called when a client has said something. If the client is unknown, it is new.
- `expired(now)` returns all clients that have been silent for more than `timeout` milliseconds. Exactly `timeout` is still fine.

# The rules

- Whoever was silent the longest is first in the list. If two clients were heard at the same time, the one whose `heard` was called first is first.
- After a client was reported, it is forgotten. If it is heard again later, it is new.
- `now` never becomes smaller from call to call.
- `expired` is called very often, and usually nobody has expired. So it must not look at all clients.

# Example

```
Monitor m(100);
m.heard(1, 0)
m.heard(2, 50)
m.heard(1, 60)
m.expired(150)   -> empty
m.expired(151)   -> 2
m.expired(400)   -> 1
m.expired(500)   -> empty
```

# What I will ask

- How long do `heard` and `expired` take in your solution?
