# The story

A shop sends parcels. The fee comes from the function `legacy_fee`, which is many years old. The person who wrote it does not work here any more. It is right by definition, because all invoices were made with it. Now customers want to know why they pay 87 dollars, and nobody can tell them.

# What is already there

The file `support/legacy_fee.h` has the struct `Parcel` and the function `legacy_fee(parcel)`. You can read the file, but not change it. All amounts are in cents.

# What to build

- `explain_fee(parcel)` returns the fee as a list of parts. Each `Part` has a `name` and an `amount`.

There are six possible parts, always in this order:

- `base`: the price for the country, without anything else.
- `weight`: what is added for a heavy parcel.
- `express`: what express adds.
- `insurance`: what is added for a valuable parcel.
- `fragile`: what is added for a fragile parcel.
- `member`: the discount for members. This amount is negative.

# The rules

- For every parcel, the sum of all parts is exactly `legacy_fee(parcel)`.
- `amount` is by how much the fee changes in this step. For example, `express` is the fee after express minus the fee before.
- A part with the amount 0 is not in the list.
- Do not call `legacy_fee` in your code. Someday, we want to delete it.
- The old code is confusing, and some of its rules are surprising. Find out what it does, and do the same.
- The tests only check the result. I will look at the code myself: every rule should be in one place, and a new colleague should understand it.

# Example

```
explain_fee({"RO", 3500, 5000, true, true, true})
    -> base 1500, weight 400, express 950, fragile 700
explain_fee({"FR", 400, 200000, false, true, true})
    -> base 6000, insurance 1000, member -700
```

The first parcel is express, so there is no discount for members. The second one is insured, so `fragile` costs nothing.

# What I will ask

- One line of the old function can never have an effect. Which one, and how can you be sure?
- How would you test your new code against the old one before you replace it?
