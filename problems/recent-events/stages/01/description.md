# The story

Sometimes the exchange rejects one of our orders. A few rejected orders per minute are normal. If there are suddenly thousands, something is wrong, and somebody has to look at it. So a screen always shows how many there were in the last five minutes.

# What to build

- `RecentEvents()` creates an object without any events.
- `record(now)` is called for every event. `now` is the current time in whole seconds.
- `count(now)` returns how many events happened in the last 300 seconds. `now` is the current time again.

# Which events count?

An event that happened at second `t` counts as long as `now` is smaller than `t + 300`. So it counts at `t` and at `t + 299`, and it does not count any more at `t + 300`.

# The rules

- Time is never negative, and `now` never gets smaller from one call to the next. It can stay the same for many calls, and it can jump far ahead.
- Many events can happen in the same second.
- The memory must not depend on the number of events. The tests record 5 million events and allow 100,000 bytes.
- `record` takes constant time. `count` may look at a fixed number of values, for example 300.

# Example

```
RecentEvents e;
e.count(0)    -> 0
e.record(10);
e.record(10);
e.record(300);
e.count(300)  -> 3
e.count(309)  -> 3
e.count(310)  -> 1
e.count(600)  -> 0
```

At second 310, the two events from second 10 are exactly 300 seconds old, so they do not count any more.

# What I will ask

- How would you change your solution if the time had milliseconds?
- Is it better to clean up old data in `record`, in `count`, or in a separate thread?
