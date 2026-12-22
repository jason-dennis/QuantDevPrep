Until now, an order that could not trade completely waited in the book. Some strategies do not want to wait: they want to trade now or not at all.

# What to build

Add this type to `order_book.h`, because `types.h` is read-only:

```
enum class TimeInForce { Day, IOC, FOK };
```

And give `submit` a second parameter:

```
std::vector<Trade> submit(
    const Order& order,
    TimeInForce tif = TimeInForce::Day);
```

- `Day` works as in stage 2: trade what is possible, and the rest waits in the book.
- `IOC`, "immediate or cancel": trade what is possible, by the same rules, and throw the rest away. If nothing is possible, the result is an empty list.
- `FOK`, "fill or kill": all or nothing. If the whole quantity can trade immediately at allowed prices, it does. This can be with several resting orders at several prices. Otherwise there are no trades, the result is an empty list, and the book does not change.

# The details

- An IOC or FOK order never waits in the book. So `cancel` returns `false` for it, and its id can be used again immediately.
- The checks for bad orders are the same as before and come first, for every `tif`. For example, a FOK order with the id of a waiting order throws, even if it could not trade.

# Example

```
submit({1, Sell, 100, 5})       -> {}
submit({2, Sell, 101, 5})       -> {}
// only 10 are available
submit({3, Buy, 101, 11}, FOK)  -> {}
// only 5 at 100 or lower
submit({4, Buy, 100, 6}, FOK)   -> {}
// the other 3 are dropped
submit({5, Buy, 100, 8}, IOC)   -> {{1, 5, 100, 5}}
submit({6, Buy, 101, 5}, FOK)   -> {{2, 6, 101, 5}}
best(Buy)                       -> nullopt
```
