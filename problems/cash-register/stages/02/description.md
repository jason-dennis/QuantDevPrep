# The story

The customer wants a receipt. The printer of the shop is old. It prints plain text, and it has room for exactly 30 characters in a line.

# What to build

Add one method to `CashRegister`:

- `receipt()` returns the receipt of the last sale that was paid, as one `std::string`. You can also return a `const std::string&`. Before the first sale is paid, it is empty. While the next sale is running, it still returns the receipt of the old one.

This is a complete receipt:

```
2 x Milk                  2.58
Bread                     3.50
------------------------------
TOTAL                     6.08
CASH                     10.00
CHANGE                    3.92
```

# The lines from top to bottom

- One line for every product in the sale. On the left is its name, and on the right is the price for all pieces of it together. If there is more than one piece, the quantity, a space, an `x` and another space come before the name.
- One line with 30 dashes.
- `TOTAL` with the total, `CASH` with the money from the customer, and `CHANGE` with the change.

# The rules

- The products are in the order in which they were scanned for the first time in this sale. If all pieces of a product were taken back and it is scanned again later, it counts as new and goes to the end.
- Every line has exactly 30 characters and then a `\n`, also the last line.
- The text begins at the left edge, and the amount ends at the right edge. Between them, there are spaces, at least one.
- If the text is too long for that, cut off its end, so that exactly one space is left before the amount. The quantity is a part of this text.
- An amount is written with a dot and two digits after it. 5 cents are `0.05`, and 1,000 cents are `10.00`. There is no separator for thousands.
- All names contain only ASCII characters.

# Example

A product with the name "Extremely long name of a product" costs 5 cents:

```
Extremely long name of a  0.05
```

`0.05` has 4 characters and needs one space before it, so 25 characters are left for the name. The last one of them is the space after "a".

# What I will ask

Now the shop also wants receipts by email, in HTML. Where in your code is that a small change?
