Write the class `Throttle`. Before we send a message to the exchange, we ask it whether we may. It makes sure that we never send too many messages in a short time.

The rule of the exchange: in any time span of length `window`, there are at most `limit` messages. It does not matter when this time span begins.

# What to build

- `Throttle(limit, window)` gets the largest number of messages and the length of the time span in nanoseconds. It throws `std::invalid_argument` if the limit is 0 or the window is not positive.
- `allow(now)` asks whether one message may be sent at the time `now`, in nanoseconds. It returns `true` if so. Then the message counts as sent at this time. It returns `false` if the message would break the rule. Then it is not sent, so it does not count.

# Which messages count?

A message that was sent at time `t` counts as long as `now < t + window`. At exactly `t + window` it does not count any more. `allow(now)` returns `true` if fewer than `limit` earlier messages still count.

The times never go backwards, but several calls can have the same time.

# Example

At most 2 messages in 1000 nanoseconds:

```
Throttle t(2, 1000);
t.allow(0)     -> true
t.allow(900)   -> true
// 0 and 900 still count
t.allow(999)   -> false
// 0 does not count any more
t.allow(1000)  -> true
// 900 and 1000 count
t.allow(1500)  -> false
// 900 does not count any more
t.allow(1900)  -> true
```

# A common mistake

A counter that starts again every second is not correct. With a limit of 100, somebody could send 100 messages at the end of one second and 100 more at the beginning of the next one. These are 200 messages in a very short time.

# Speed

`allow` must be fast, also with a limit of 100,000. So it must not look at all earlier messages.
