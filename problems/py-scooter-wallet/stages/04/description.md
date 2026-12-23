# The story

Some customers have two accounts by mistake and want only one. And sometimes a customer calls and asks: "how much money did I have last Monday?"

# What to build

- `merge(time, name, other)` puts the account `other` into the account `name` and closes `other`. It returns `True`. If one of the two does not exist, or if both names are the same, it returns `False`, and nothing changes.
- `balance_at(time, name, at)` returns the balance of the account at the moment `at`, which is not later than `time`. If there was no account with this name at that moment, it returns `None`.

# What happens in `merge`

- The balance of `other` is added to the one of `name`. The same is true for what they have paid, which is important for `top`.
- Rides of `other` that are not over yet belong to `name` from now on. They keep their names and their time limit. So only `name` can end them, and the money goes back to `name`.
- After that, `other` does not exist any more. Somebody can open a new account with this name. It begins with 0 again.

# The rules for `balance_at`

- The balance at `at` includes everything that happened at exactly this minute.
- Money that comes back because a ride took too long comes back exactly at t + 60, even if nobody called a method then.
- Reserved money does not belong to the balance.
- The past does not change. Before the merge, `name` had only its own money.
- For an account that was closed, `balance_at` still works for the time before it was closed. From the minute of the merge on, the result is `None`, unless there is a new account with this name.

# Example

```
w.open(0, "ann"); w.add(5, "ann", 100)
w.open(0, "bob"); w.add(5, "bob", 40)
w.merge(10, "ann", "bob")         -> True
w.balance_at(20, "ann", 9)        -> 100
w.balance_at(20, "ann", 10)       -> 140
w.balance_at(20, "bob", 9)        -> 40
w.balance_at(20, "bob", 10)       -> None
w.pay(20, "bob", 1)               -> None
```

# What I will ask

- How much memory does the past need, and how would you make it smaller?
- Which other changes would be difficult to undo, if a merge was a mistake?
