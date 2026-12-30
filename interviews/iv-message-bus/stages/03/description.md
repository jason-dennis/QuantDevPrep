# What is new

Two bugs were found in the program. Somebody forgot to call `unsubscribe`, and the handler used an object that was already deleted. And at the end of the program, the bus was destroyed first, and then somebody called `unsubscribe` on it.

Write the class `Subscription` and a new method:

- `bus.listen(topic, handler)` works like `subscribe`, but returns a `Subscription` instead of an id.
- When a `Subscription` is destroyed, its handler is unsubscribed, with the same promise as in stage 2.
- `cancel()` does this earlier. A second call does nothing.
- `if (subscription)` says whether it still has a handler to unsubscribe.
- `Subscription()` is empty.

# The rules

- A `Subscription` can be moved, but not copied. After moving, the source is empty. If the target had a handler, that one is unsubscribed first. Moving to itself changes nothing.
- The bus may be destroyed before the `Subscription`. Then destroying or cancelling it does nothing bad.
- A handler may cancel its own `Subscription` while it is running.
- `subscribe` and `unsubscribe` still work as before.

# Example

```
{
    Subscription s = bus.listen("prices", print);
    bus.publish("prices", "10")    -> 1
}
bus.publish("prices", "11")        -> 0
```

# What I will ask

- How does your `Subscription` know whether the bus is still there? Is this safe with several threads?
