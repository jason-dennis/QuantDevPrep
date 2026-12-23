# The story

A company rents out electric scooters. Every customer has an account with some money. They put money into it and pay for their rides with it.

This problem has four stages, like many online assessments. In each stage, you get new methods, and the old ones must still work.

# What to build

Write the class `Wallets`. Every method gets the current time as its first parameter. It is a whole number of minutes and never gets smaller. You do not need it in this stage.

- `Wallets()` creates an object without any accounts.
- `open(time, name)` opens an account with the balance 0. `name` is the name of the customer. It returns `True`, or `False` if there already is an account with this name.
- `add(time, name, amount)` puts money into the account. `amount` is a whole number of cents, larger than 0. It returns the new balance.
- `pay(time, name, amount)` takes money from the account. `amount` is a whole number of cents, larger than 0. It returns the new balance.

# The rules

- `add` and `pay` return `None` if there is no account with this name.
- `pay` also returns `None` if there is not enough money. Then nothing changes.
- It is fine if the balance is exactly 0 after paying.

# Example

```
w = Wallets()
w.open(1, "ann")        -> True
w.open(2, "ann")        -> False
w.add(3, "ann", 500)    -> 500
w.pay(4, "ann", 200)    -> 300
w.pay(5, "ann", 301)    -> None
w.pay(6, "bob", 1)      -> None
```

# What I will ask

Why do we calculate in cents and not with floats?
