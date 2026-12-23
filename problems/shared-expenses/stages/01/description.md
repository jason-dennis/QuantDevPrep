# The story

Four friends are on a trip. Ann pays the hotel, Bob pays the dinner, and Cat was not at the dinner. At the end, nobody knows any more who owes what. So they write every payment into an app, and the app keeps one number for each person: the balance.

# What to build

Write the class `Wallet`. A new wallet has no people.

- `add_person(name)` adds a person whose balance is 0. `name` is the name of the person. It returns `true`, or `false` if there already is a person with this name. Then nothing changes.
- `pay(payer, amount, people)` stores one payment. `payer` is the name of the person who paid. `amount` is how much they paid, in cents. `people` are the names of everybody who shares the cost. It returns `true` if the payment is valid. Otherwise it returns `false`, and no balance changes.
- `balance(name)` returns the balance of a person in cents. A positive number means that this person gets money back, a negative number means that they owe money. For an unknown name, it is 0.

# When is a payment valid?

- `amount` is larger than 0.
- `people` is not empty, and no name is in it twice.
- The payer and everybody in `people` were added before. The payer does not have to be in `people`.

# How a payment changes the balances

- The balance of the payer grows by `amount`.
- `amount` is divided equally between `people`, and the balance of each of them falls by their share. If the payer is in `people` too, both changes count.
- Shares are whole cents. If the amount cannot be divided exactly, some cents are left. The first people in the list pay one cent more each, until no cent is left.

So the sum of all balances is always 0.

# Example

```
Wallet w;
w.add_person("ann"), ("bob"), ("cat")    -> true
w.pay("ann", 1000, {"ann", "bob", "cat"})
                      -> true    // 334, 333, 333
w.balance("ann")      -> 666
w.balance("bob")      -> -333
w.pay("bob", 500, {"cat"})               -> true
w.balance("bob")      -> 167
w.balance("cat")      -> -833
w.pay("bob", 500, {"dan"})               -> false
```

# What I will ask

Why do we store one balance for each person, and not a list of who owes how much to whom?
