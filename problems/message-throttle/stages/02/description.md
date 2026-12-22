Several clients share one connection to the exchange, called the session. The exchange limits the whole session. In addition, we limit every single client, so that one of them cannot use up everything.

# What to build

Keep `Throttle` and add this to the same file:

```
using ClientId = std::uint32_t;

struct Limit {
    // the largest number of messages ...
    std::size_t count;
    // ... in any time span of this length
    Nanos window;
};

class SessionThrottle {
public:
    SessionThrottle(Limit session,
                    Limit per_client);
    bool allow(ClientId client, Nanos now);
};
```

- `session` is the limit for the messages of all clients together.
- `per_client` is the limit for the messages of one client. Every client has the same limit, but each one is counted separately. The windows of the two limits can have different lengths.
- The constructor throws `std::invalid_argument` if one of the two limits has a count of 0 or a window that is not positive.
- `allow(client, now)` asks whether this client may send one message now. It returns `true` only if there is room in both limits, the one of the session and the one of this client.

# The rules

- If the result is `true`, the message counts in both limits.
- If the result is `false`, the message counts in neither of them, even if only one limit was full.
- Clients do not register. A client that has not sent anything yet simply has no messages that count.
- The rule about which messages count is the same as in stage 1. The times never go backwards, over all clients together.

# Example

The session allows 3 messages in 1000 nanoseconds, and every client allows 1:

```
SessionThrottle t({3, 1000}, {1, 1000});
t.allow(1, 0)     -> true
// client 1 is at its limit
t.allow(1, 1)     -> false
// the refused message used no place in the session
t.allow(2, 2)     -> true
t.allow(3, 3)     -> true
// the session is full
t.allow(4, 4)     -> false
// client 4 still has its own place
t.allow(4, 1000)  -> true
```
