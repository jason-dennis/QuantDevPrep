# The story

"But I only had a salad!" Equal shares are not always fair. Sometimes a couple counts twice, and sometimes everybody knows exactly what they had. More rules will come, so the wallet should not know the single rules. It only knows that something can divide an amount.

# What to build

An interface and three classes:

```
class Split {
public:
    virtual ~Split() = default;
    virtual std::optional<std::vector<long>> shares(
        long amount, std::size_t people) const = 0;
};
```

- `shares(amount, people)` divides `amount` cents between a number of `people`. It returns one share for each of them, in the order of the list. If this split cannot be used for this amount or this number of people, it returns `nullopt`.
- `EqualSplit()` divides equally, exactly as in stage 1.
- `WeightSplit(weights)` has one whole number for each person. With the weights 2, 1, 1, the first person pays half of the amount.
- `ExactSplit(amounts)` has the exact share in cents for each person.

`pay` gets a fourth parameter:

- `bool pay(payer, amount, people, const Split& split = EqualSplit())`. `split` says how to divide the amount. If it returns `nullopt`, the payment is not valid: the result is `false`, and nothing changes. Everything else is the same as in stage 1.

# The rules for the weights

- Every share is amount * weight / sum of all weights, rounded down.
- Then some cents can be left. Go through the list from the beginning and give one cent to each person whose weight is not 0, until no cent is left.
- A weight of 0 is allowed. This person pays nothing.
- The result is `nullopt` if the number of weights is not `people`, if a weight is negative, or if all of them are 0.

# The rules for exact amounts

- The result is `nullopt` if the number of amounts is not `people`, if one of them is negative, or if their sum is not exactly `amount`.

# Example

```
pay("ann", 1000, {"ann", "bob", "cat"},
    WeightSplit({0, 2, 1}))        -> true
    // ann 0, bob 667, cat 333
pay("ann", 1000, {"bob", "cat"},
    ExactSplit({700, 300}))        -> true
pay("ann", 1000, {"bob", "cat"},
    ExactSplit({700, 200}))        -> false
```

In the first call, the shares are 666.67 and 333.33. Rounded down, one cent is left. Ann has the weight 0, so Bob gets it.

# What I will ask

- What do you have to change for a new rule, for example a split in percent?
- Who should check whether a split is valid, the split itself or the wallet?
