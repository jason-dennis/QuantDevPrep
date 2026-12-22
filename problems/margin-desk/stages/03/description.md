# The story

We have 20,000 accounts now, and new prices arrive all the time. `evaluate` is called after almost every new price. In most calls, only one or two symbols have a new price, and most accounts do not even have these symbols.

# What to build

All methods and all results are exactly the same as in stage 2. Only the time matters now:

- `evaluate()` only looks at accounts that could have a new status. These are the accounts that have a position in a symbol with a new price, and the accounts that were changed by `open_account` or `set_position` since the last call.
- The same counts for every round inside `evaluate`. After the prices have fallen in step 3, only the accounts with these symbols can be affected.

# The rules

- An account that had a symbol before, but does not have it any more, must not cost time when the price of this symbol changes.
- One test calls `evaluate` 100,000 times with 20,000 accounts and one new price each time. Another one needs 20,000 rounds in a single call. A solution that looks at all accounts every time is stopped after 10 seconds.

# Example

There are 20,000 accounts, and each of them has its own symbol. Then one new price means that `evaluate` looks at one account:

```
set_price("S7", 100);
evaluate()   -> {"a7=warning"}
```

# What I will ask

- What do you do if almost every account has the same popular symbol?
- Which part of this could run on several threads?
