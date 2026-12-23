# The story

The marketing team has a new idea every week: 10 percent off, a voucher over 5 dollars, three for the price of two. Your colleague wants to add one more parameter to `total` for each of them. You have a better plan: a discount is an object, and the basket does not have to know how it works.

# What to build

- `add_discount(discount)` adds a discount to the basket.
- `total()` has no parameter any more. It returns the price after all discounts.

A discount is any object with the method `amount(items, left)`:

- `items` is the dict of the basket, as in stage 1. The discount does not change it.
- `left` is what the customer still has to pay, after the discounts before this one.
- It returns how many cents this discount takes off, a whole number of at least 0.

Write these three classes:

- `PercentOff(percent)`: the customer pays only `100 - percent` percent of `left`, rounded down. `percent` is a whole number from 0 to 100.
- `Voucher(value, minimum=0)`: takes `value` cents off if all items together cost at least `minimum`, without any discounts. Otherwise, it takes off nothing.
- `ThreeForTwo(name)`: of every three pieces of the item with this name, one is free. If the item is not in the basket, it takes off nothing.

# The rules

- The discounts are used in the order in which they were added. The order can change the result.
- The total never becomes negative. If a discount is larger than what is left, only the rest is taken off.
- Discounts are calculated when `total()` is called. So items that are added later count too.
- `total()` can be called several times and always has the same result.
- `merge` does not take over the discounts of the other basket.

# Example

```
b = Basket(); b.add("tea", 300, 7)          // 2100
b.add_discount(ThreeForTwo("tea"))          // 2 are free: 1500
b.add_discount(PercentOff(10))              // 1350
b.add_discount(Voucher(500, 2000))          // 850
b.total()    -> 850
```

The voucher counts because the items cost 2100 before all discounts.

# What I will ask

- Somebody wants to sell only the best discount to each customer, not all of them. What do you change?
- Why is it better that the basket limits the amount and not each discount?
