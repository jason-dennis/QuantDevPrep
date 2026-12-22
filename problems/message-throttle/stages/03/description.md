Now every strategy runs on its own thread, and all of them use the same `SessionThrottle`. Instead of asking again and again after a "no", they want to know when to come back.

# What I need

- `SessionThrottle::allow` can be called from several threads. The limits must hold at any time, and no place may get lost.
- Every thread reads the clock itself, so the times can arrive slightly out of order. If a time is older than one that was already used, treat it as that newer time.
- `Nanos ready_at(ClientId client, Nanos now) const` returns the first time, not before `now`, at which a message of this client would be allowed if nobody else sends anything. It does not change anything. The rule about old times holds here too.
- `Throttle` itself can stay without protection.
