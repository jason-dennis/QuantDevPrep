# The story

"Why do I have to pay 850 cents?" The customer wants to see every step. Your colleague has already begun to write a second function that calculates everything again, only with texts. You know how this ends: one day, the receipt and the total are different.

# What to build

- `receipt()` returns a list of lines. Each line is a tuple with the fields `text` and `amount`. You can write your own type for it, for example with `NamedTuple`, but it must be equal to a normal tuple.

First, there is one line for each item, in the order of the basket:

- `text` is the count, the text `" x "` and the name, for example `"7 x tea"`. `amount` is price * count.

Then come the discounts, in their order. Their `amount` is negative.

A discount now has the method `parts(items, left)` instead of `amount`. It returns a list of pairs `(text, amount)`, with amounts of at least 0. So one discount can have several lines. The three classes always return one part, with these texts:

- `PercentOff`: `"percent off"`
- `Voucher`: `"voucher"`
- `ThreeForTwo`: `"three for two: "` and the name of the item

# The rules

- `left` is what is left before this discount, also if it has several parts.
- The parts are taken off one after the other. If a part is larger than what is left at this moment, only the rest is taken off.
- A part that takes off nothing in the end has no line. Items that cost nothing do have a line.
- `total()` is always the sum of all amounts in `receipt()`. Make sure that they can never be different.

# Example

```
b.receipt()
    -> ("7 x tea", 2100)
       ("three for two: tea", -600)
       ("percent off", -150)
       ("voucher", -500)
b.total()
    -> 850
```

# What I will ask

- The receipt should be in three languages. Where do the texts belong?
- You have changed the method of all discounts. How could you have done that without breaking the discounts of other people?
