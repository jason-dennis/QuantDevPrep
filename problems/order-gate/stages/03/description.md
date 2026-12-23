# The story

Two more things can go wrong. A program in an endless loop sends thousands of orders per second. And a program that gets one rejection after the other probably does not understand the situation any more. In the first case, we slow it down. In the second case, we stop it completely until a human has looked at it.

# What to build

`Limits` gets three more members, in this order after the others:

- `std::size_t max_orders`: how many orders may be accepted within one time window. At least 1.
- `Nanos window`: the length of the window in nanoseconds. At least 1. `Nanos` is `std::int64_t`.
- `int max_rejects`: after this many rejections in a row, the gate is blocked. At least 1.

Without values, `max_orders` and `max_rejects` are the largest possible numbers of their types, and `window` is 1.

`Verdict` gets the values `TooFast` and `Blocked`. The class changes like this:

- `check(now, order)` gets the current time in nanoseconds as its first parameter. It never gets smaller from one call to the next.
- `bool is_blocked() const` returns whether the gate is blocked.
- `void block()` blocks the gate at once. This is the red button for a human.
- `void release()` opens the gate again. The number of rejections in a row begins at 0 again.

# The rules for `TooFast`

- This is checked last, after `PositionLimit`.
- The order is `TooFast` if there are already `max_orders` accepted orders whose time is later than `now - window`. So an order that was accepted exactly `window` nanoseconds ago does not count any more.
- Only accepted orders count, not rejected ones.

# The rules for `Blocked`

- While the gate is blocked, every call of `check` returns `Blocked`, without looking at the order.
- Every result other than `Ok` and `Blocked` is a rejection. An accepted order sets the number of rejections in a row back to 0.
- The call that reaches `max_rejects` still returns its own reason. The calls after it return `Blocked`.
- `fill`, `cancel` and `position` work as before, also when the gate is blocked.

# Example

`max_orders` is 2, `window` is 100, and `max_rejects` is 3.

```
check(0, good)      -> Ok
check(50, good)     -> Ok
check(99, good)     -> TooFast    // rejection 1
check(100, good)    -> Ok         // the one from 0 is gone
check(110, bad)     -> BadOrder   // rejection 1
check(120, good)    -> TooFast    // rejection 2
check(130, bad)     -> BadOrder   // rejection 3: blocked
check(500, good)    -> Blocked
release()
check(500, good)    -> Ok
```

# What I will ask

- How much memory does the time window need at most?
- After `block`, there are still open orders at the exchange. What should happen to them?
