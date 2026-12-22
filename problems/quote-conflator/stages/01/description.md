The feed calls `publish`, and the strategy calls `poll` when it has time. For now, both happen on one thread.

# What I need

- `publish(symbol, quote)` stores the newest quote of a symbol. An older quote that nobody has read yet is replaced.
- `poll()` returns one waiting update and removes it, or `nullopt` if nothing is waiting.
- Updates come out in the order in which their symbols started to wait. A newer quote for a symbol that is already waiting does not change its place. Otherwise a very active symbol would never get its turn, or would push all others back.
- `pending()` is the number of symbols that are waiting.

# Example

```
publish(AAPL, 10/11); publish(MSFT, 20/21); publish(AAPL, 12/13);
poll() -> AAPL 12/13
poll() -> MSFT 20/21
poll() -> nullopt
```

Every operation should take constant time, however far behind the strategy is.
