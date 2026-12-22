# The story

Until now, the archive was filled once in the evening. Now we want to use it during the day, while new trades keep coming in.

# What to build

Add one method:

- `void add(Trade trade)` adds one trade. From now on, `find` and `volume` include it.

# The rules

- Among trades with the same symbol and the same time, the one that was added later comes later in the result of `find`. Trades from the constructor count as added before all others.
- Almost all trades arrive in the order of their time. For these, `add` must not touch the older trades.
- A few trades arrive late, sometimes by hours. Then `add` may take longer, for example time proportional to the number of trades of this symbol. But all results must be right immediately after it.
- `volume` is still fast, also if it is called after every single `add`. The tests do this 300,000 times.
- The archive can be empty at the beginning.

# Example

```
TradeArchive a({{"X", 10, 1, 5}, {"X", 30, 2, 7}});
a.add({"X", 40, 3, 1});
a.add({"X", 20, 4, 2});     // late
a.add({"X", 30, 5, 3});     // late, same time
a.find("X", 20, 30)
    -> {"X", 20, 4, 2}, {"X", 30, 2, 7}, {"X", 30, 5, 3}
a.volume("X", 0, 100)  -> 18
a.volume("X", 0, 20)   -> 7
```

# What I will ask

- What does a late trade cost in your solution, and when would that become a problem?
- Which data structure would you use if every second trade was late?
