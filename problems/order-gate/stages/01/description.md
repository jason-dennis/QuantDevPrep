# The story

In a famous case, a trading company lost hundreds of millions of dollars in less than an hour, because a program sent wrong orders. Since then, every order has to pass a check before it goes to the exchange. This check is simple, but it must never be wrong, and it must be fast.

# What is already there

An `Order` has an `id`, a `symbol`, a `side` (buy or sell), a `quantity` in pieces, and a `price` for one piece in cents. `Limits` has the two limits of this stage.

# What to build

Write the class `OrderGate`.

- `OrderGate(limits)` creates a gate with these limits. Both limits are larger than 0.
- `check(order)` returns whether the order may be sent. If not, it returns the reason.

# The rules

`check` tests these conditions in this order, and returns the first reason that applies:

- `Verdict::BadOrder` if the quantity or the price is not larger than 0.
- `Verdict::TooLarge` if the quantity is larger than `max_quantity`.
- `Verdict::TooExpensive` if quantity times price is larger than `max_value`.
- Otherwise, `Verdict::Ok`.

A program with a bug can send any number. Quantity times price can be larger than what fits into 64 bits, and the result must be right anyway.

# Example

`max_quantity` is 1000 and `max_value` is 50000.

```
quantity 100,  price 500   -> Ok            // exactly 50000
quantity 100,  price 501   -> TooExpensive
quantity 1001, price 1     -> TooLarge
quantity 1001, price 0     -> BadOrder
```

# What I will ask

What happens in C++ when a signed multiplication does not fit into the type?
