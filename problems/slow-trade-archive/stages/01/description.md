# The story

This class was written years ago for a small amount of data. A trade happens at an exchange when somebody buys and somebody sells. People ask the archive for all trades of one share in a certain time, or for the number of shares that were traded. With today's data, one question takes a second, and there are many thousands of questions.

Read the code first and tell me what is slow and why. Then rewrite it.

# What the code does

A `Trade` has these fields. You must not change them:

- `symbol`: the short name of the share, for example `X`.
- `time`: when it happened, as a whole number. It can be negative.
- `price`: the price of one share.
- `quantity`: how many shares were traded.

The class has a constructor and two methods:

- `TradeArchive(trades)` stores a list of trades. They can be in any order.
- `find(symbol, from, to)` returns all trades of this symbol with `from` <= `time` <= `to`. They are ordered by time. Trades with the same time stay in the order in which they were in the list. If there are none, the result is empty.
- `volume(symbol, from, to)` returns the sum of the quantities of exactly these trades. If there are none, it is 0.

If `from` is larger than `to`, no trade fits. `from` and `to` can be any 64-bit numbers.

# What to do

- Change whatever you like inside the class. You can also change how parameters are passed, for example `const std::string&` instead of `std::string`, and you can remove the public member `data`.
- All three functions must return exactly the same as before.
- 200,000 trades and 300,000 questions together should take less than a second or two. The time for `volume` must not depend on how many trades are in the range.

The small tests already pass with the old code. The big ones do not, because they are stopped after 10 seconds.

# Example

```
TradeArchive a({{"X", 30, 100, 5},
                {"Y", 10, 50, 1},
                {"X", 10, 101, 7},
                {"X", 20, 102, 2}});
a.find("X", 10, 20)
    -> {"X", 10, 101, 7}, {"X", 20, 102, 2}
a.volume("X", 10, 30)  -> 14
a.volume("X", 11, 19)  -> 0
a.volume("Z", 0, 100)  -> 0
```

# What I look at

The tests only check the results and the time. In an interview, I also read the code:

- Is there still any copy that nobody needs?
- Would a new colleague understand the class without asking you?
- What can the caller do with the object that they should not be able to do?

# What I will ask

Somebody wants `find` in constant time, for any range. What do you answer?
