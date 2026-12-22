# The story

A customer puts products on the counter. The cashier scans them one by one, the display shows the total, and the customer pays. This is one sale. Then the next customer comes, and a new sale begins.

Every product has a code, the number behind the bars on the package. The register knows all products of the shop.

# What to build

The type `Product` is already in the file. It has a `name` and a `price` for one piece.

- `CashRegister(products)` creates a register. `products` is a map from the code of a product to its `Product`. At the beginning, the current sale is empty.
- `scan(code)` adds one piece of the product with this code to the current sale and returns `true`. If no product has this code, it returns `false`, and nothing changes.
- `take_back(code)` removes one piece of this product from the current sale, because the customer does not want it any more. It returns `true` if there was one. If this product is not in the current sale, it returns `false`.
- `total()` returns the sum of the prices of all pieces in the current sale. For an empty sale, it is 0.
- `pay(cash)` tries to finish the sale. `cash` is the amount that the customer gives. If the sale is not empty and `cash` is at least the total, the sale is finished, and the result is the change, which is `cash` minus the total. After that, the current sale is empty, and the next one can begin. Otherwise the result is `nullopt`, and the sale stays as it is.

# The rules

- Prices are never negative. A product can cost 0, for example a paper bag. A sale with only such products can be paid with 0.
- The same product can be scanned many times.

# Example

Code "10" is Milk for 129, and code "11" is Bread for 350.

```
scan("10")       -> true
scan("11")       -> true
scan("10")       -> true
scan("99")       -> false
total()          -> 608
pay(600)         -> nullopt    // not enough
take_back("10")  -> true
total()          -> 479
pay(500)         -> 21
total()          -> 0
```

# What I will ask

- Why are the amounts not `double`?
- What do you store for a product that was scanned ten times? Before you decide, think about the receipt that we will need next.
