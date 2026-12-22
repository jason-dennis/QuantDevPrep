Now buyers and sellers meet. An incoming order trades with the other side of the book as long as the prices allow it, and what is left waits in the book.

# The rules

- A buy order trades with sell orders at its price or lower. A sell order trades with buy orders at its price or higher.
- The best price goes first. At the same price, the order that has waited longest goes first.
- The trade happens at the price of the resting order. The incoming order may get a better price than it asked for.
- `submit` returns the trades in the order in which they happen, one per resting order.
- A partly filled resting order keeps its place in the queue.
- Orders that are completely filled are gone. Cancelling them returns `false`, and their id can be used again.

# Example

```
submit({1, Sell, 101, 10})  -> {}
submit({2, Sell, 100, 5})   -> {}
submit({3, Buy, 101, 12})   -> {{2, 3, 100, 5}, {1, 3, 101, 7}}
volume_at(Sell, 101)        -> 3
```
