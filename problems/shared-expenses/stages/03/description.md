# The story

The trip is over. Everybody wants to pay their debts, but with as few transfers as possible. If Ann owes 10 to Bob and Bob owes 10 to Cat, Ann can simply pay Cat.

# What to build

```
struct Payment {
    std::string from;
    std::string to;
    long amount;

    bool operator==(const Payment&) const = default;
};

std::vector<Payment> settle() const;
```

- `settle()` returns a list of payments. If all of them are made, every balance is 0. `from` pays `amount` cents to `to`. It is only a proposal, so the balances in the wallet do not change.

# How the payments are chosen

Repeat this until all debts are cleared:

- Take the person who owes the most at the moment, and the person who gets the most. If several have the same amount, take the one whose name comes first in alphabetical order.
- The first one pays the second one. The amount is the smaller one of the two numbers. So at least one of them is done.

If nobody owes anything, the list is empty.

# The rules

- With `n` people, there are never more than `n - 1` payments.
- There can be 100,000 people. Do not search through all of them for every payment.

# Example

The balances are ann 500, bob -300, cat 100, dan -300.

```
settle()
    -> bob pays 300 to ann
       dan pays 200 to ann
       dan pays 100 to cat
```

At the beginning, Bob and Dan owe the same, and Bob comes first in the alphabet. After his payment, Ann still gets 200.

# What I will ask

Is this always the smallest possible number of payments? Try the balances 5, 5, -4, -3, -3 and compare.
