# The story

Every single order can be small and harmless. But if a program sends a thousand of them, all in the same direction, the company suddenly owns far too much. So we also limit the position.

It is not enough to look at what we already have. There are also orders that were sent, but not executed yet. In the worst case, all of them are executed.

# What to build

- `Limits` gets a third member after the other two: `std::int64_t max_position`. It is larger than 0. Without a value, it is the largest possible number, `INT64_MAX`.
- `Verdict` gets the value `PositionLimit`.
- `check(order)` now also remembers the order if the result is `Ok`. We say that the order is open.
- `bool fill(id, quantity)` is called when the exchange has executed `quantity` pieces of an open order. It can be a part of the order or everything that is left. If nothing is left, the order is not open any more.
- `bool cancel(id)` is called when the rest of an open order will not be executed. After that, the order is not open any more.
- `std::int64_t position(symbol) const` returns the position: all executed buys minus all executed sells of this symbol. For an unknown symbol, it is 0.

`fill` and `cancel` return `false` and change nothing if no order with this `id` is open. `fill` also does so if `quantity` is not larger than 0, or larger than what is left of the order.

# When is an order over the limit?

`max_position` is the limit for each symbol and for both directions. The position must never be larger than `max_position` and never smaller than `-max_position`, no matter which open orders are executed.

- For a buy order: position plus the rest of all open buy orders plus this order must not be larger than `max_position`. Open sell orders do not help, because maybe they are never executed.
- For a sell order: position minus the rest of all open sell orders minus this order must not be smaller than `-max_position`.

`PositionLimit` is the last reason that is checked, after the ones from stage 1.

# One more bad order

An order is also a `BadOrder` if an order with the same `id` is open. When that one is not open any more, the `id` can be used again.

# The rules

- An order that is not `Ok` changes nothing.
- All methods take constant time on average.

# Example

`max_position` is 100, and the other limits are very large. All orders are for the same symbol.

```
check(1, Buy, 60)     -> Ok
check(2, Buy, 50)     -> PositionLimit   // 110
check(3, Sell, 100)   -> Ok
fill(1, 20)           -> true
position              -> 20
cancel(1)             -> true
check(4, Buy, 80)     -> Ok              // 20 + 80
fill(3, 100)          -> true
position              -> -80
check(5, Sell, 21)    -> PositionLimit
```

# What I will ask

- The connection breaks after an order was sent, and nobody knows whether it was executed. What should the gate assume?
- A fill comes in before the function that sends the order has returned. Is this a problem?
