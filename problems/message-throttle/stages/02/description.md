Several clients share one session. The exchange limits the session, and we limit every client, so that a single one cannot use up everything.

# What I need

```
using ClientId = std::uint32_t;

struct Limit {
    std::size_t count;
    Nanos window;
};

class SessionThrottle {
    SessionThrottle(Limit session, Limit per_client);
    bool allow(ClientId client, Nanos now);
};
```

- A message needs room in both limits. The two windows can have different lengths.
- If one of the limits says no, the message must not use up a place in the other one.
- A client is new when its first message arrives. It does not have to register.
- Bad limits throw `std::invalid_argument` in the constructor, not later.
