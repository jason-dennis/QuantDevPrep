Now every client runs on its own thread, and all of them use the same `SessionThrottle`. After a "no", they do not want to ask again and again. They want to know when it makes sense to come back.

# What to build

`SessionThrottle::allow` can now be called from several threads at the same time. Also add this method, which can be called from any thread too:

```
Nanos ready_at(ClientId client, Nanos now) const
```

It returns the earliest time at which `allow` would return `true` for this client, if nobody else sends anything in the meantime. Both limits count. The result is never earlier than `now`. If the client may send immediately, the result is `now`. The method changes nothing: it sends no message and remembers no time.

`Throttle` itself is only used inside `SessionThrottle`, so it does not need its own protection.

# Several threads

- The limits hold at every moment, however many threads ask at the same time.
- No place gets lost: if there is room in both limits, `allow` returns `true`.

# Times that arrive too late

Every thread reads the clock itself. So a thread with an older time can come after a thread with a newer one. Times can now go backwards a little.

- The throttle remembers the newest time that was ever passed to `allow`, also if the answer was "no".
- If `allow` or `ready_at` gets an older time, it uses the newest one instead. So `ready_at` never returns a time before the newest one either.

# Example 1: ready_at

The session allows 3 messages in 1000 nanoseconds, and every client allows 1 in 400:

```
SessionThrottle t({3, 1000}, {1, 400});
t.allow(1, 100)     -> true
// client 1 has to wait for 100 + 400
t.ready_at(1, 100)  -> 500
// client 2 can send now
t.ready_at(2, 100)  -> 100
t.allow(2, 200)     -> true
t.allow(3, 300)     -> true
// the session is full until 100 + 1000
t.ready_at(1, 300)  -> 1100
```

# Example 2: an old time

```
SessionThrottle t({2, 100}, {2, 100});
t.allow(1, 1000)  -> true
// counts as sent at 1000
t.allow(1, 900)   -> true
t.allow(2, 1050)  -> false
// both messages count until 1100
t.ready_at(2, 0)  -> 1100
```
