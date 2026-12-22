# The story

This week, there are three bottles of milk for the price of two. Next week, there is 10 % off for large sales. The week after that, the owner has an idea that nobody knows yet. So the register should not know the single offers. It only knows that there is something that can calculate a discount.

# What to build

First, these two types. `Line` is one product in the current sale:

```
struct Line {
    std::string code;
    std::string name;
    long price;     // for one piece, in cents
    int quantity;
};

class Offer {
public:
    virtual ~Offer() = default;
    virtual std::string name() const = 0;
    virtual long discount(
        const std::vector<Line>& lines) const = 0;
};
```

- `Offer::name()` is the text for the receipt.
- `Offer::discount(lines)` returns how many cents the customer saves with this offer. `lines` are all products of the sale with their normal prices, in the order of the receipt.

Then two kinds of offers:

- `MultiBuy(name, code, take, pay)` is for one product, the one with this `code`. For every complete group of `take` pieces, the customer only pays for `pay` pieces. The rest has the normal price. The constructor throws `std::invalid_argument` if `take` is not positive, if `pay` is negative, or if `pay` is larger than `take`.
- `PercentOff(name, percent, minimum)` is for the whole sale. If the sum of all normal prices is at least `minimum` cents, the customer saves `percent` percent of this sum, rounded down to whole cents. Otherwise the discount is 0. The constructor throws `std::invalid_argument` if `percent` is below 0 or above 100.

And one method of `CashRegister`:

- `void add_offer(std::unique_ptr<Offer> offer)` adds an offer. It counts from now on, for the current sale and for all later ones.

# How the discounts are applied

- `total()` is the sum of the normal prices minus all discounts. `pay` uses this total too.
- Each offer calculates its discount from the normal prices. The offers do not know about each other.
- Subtract the discounts in the order in which the offers were added. The total never goes below 0. If a discount is larger than what is left, only the rest is subtracted.
- On the receipt, every discount has a line of its own, after the products and before the dashes. It has the name of the offer and the subtracted amount with a minus. If nothing was subtracted, there is no line.

# Example

Milk costs 129 and Bread costs 350. The offers are `MultiBuy("Milk week", "10", 3, 2)` and `PercentOff("Big sale", 10, 700)`. The customer buys 3 Milk and 1 Bread and pays 1,000.

```
3 x Milk                  3.87
Bread                     3.50
Milk week                -1.29
Big sale                 -0.73
------------------------------
TOTAL                     5.35
CASH                     10.00
CHANGE                    4.65
```

The normal sum is 737. 10 % of that is 73.7, and the customer saves 73. It does not matter for `Big sale` that `Milk week` has already made the sale cheaper.

# What I will ask

- The owner wants only the best offer to count, not all of them. Who should decide that?
- What would you have to do for the offer "second bottle at half price"?
