Some strategies want to trade now or not at all.

# What I need

`submit` gets a second parameter, `TimeInForce tif`, with the default `Day`.

- `Day` is what we have so far.
- `IOC`, immediate or cancel: trades what is possible, and the rest is dropped.
- `FOK`, fill or kill: either the whole quantity trades immediately, or nothing happens at all.

```
enum class TimeInForce { Day, IOC, FOK };
```

An IOC or FOK order never appears in the book, so it cannot be cancelled later and its id is free again. The checks for bad orders stay the same.
