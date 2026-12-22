# The story

A warning alone does not bring our money back. From now on, if the equity of an account falls below 20 %, we close the account: we sell all its positions ourselves. But when we sell a lot of one share at once, its price falls. And the lower price can be the end of the next account.

# What to build

The status `critical` does not exist any more. Its new name is `closed`, and it means more than before.

- `evaluate()` now also closes accounts, see below.
- `void set_depth(const std::string& symbol, std::int64_t quantity)` says how strongly our sales push the price of a symbol down: by one cent for every `quantity` pieces. `quantity` is positive. For a symbol without a depth, our sales do not change the price.
- `std::int64_t cash(const std::string& account) const` returns the cash of an account now.
- `std::int64_t price(const std::string& symbol) const` returns the price of a symbol that counts now. New prices from `set_price` that `evaluate` has not applied yet are not included.

`cash` and `price` are only called for accounts and symbols that the desk knows.

# What evaluate does

First, it applies all new prices, as before. Then it works in rounds. One round has three steps:

- Step 1: find all accounts that are not closed yet and whose equity is less than 20 % of their value, at the current prices. If there are none, the rounds are over.
- Step 2: close all these accounts. Each of their positions is sold at the current price, and quantity times price is added to the cash. Afterwards, these accounts have no positions, and their status is `closed`. The prices do not change during this step, so all accounts of a round get the same prices.
- Step 3: change the prices. For every symbol, add up the pieces that were sold in this round by all accounts together, divide this by the depth of the symbol, and round down. The price falls by this number of cents. It never falls below 1, but a price that is already 0 stays 0.

Then the next round begins with step 1 and the new prices.

At the end, every account that is not closed gets the status `ok` or `warning`, at the last prices. As before, `evaluate` returns all accounts whose status is different from the last `evaluate`.

# Closed accounts

- A closed account stays closed, also if prices rise.
- `set_position` has no effect on a closed account.
- `open_account` opens a closed account again, with the new cash and without positions. It counts as `ok` until the next `evaluate`. The result of that `evaluate` is still compared with the last status that was returned. So if it was `closed` and is closed again immediately, it is not in the result.

# Example

The accounts `ann` with a cash of -8,100 and `bob` with a cash of -7,900 both have 100 pieces of X. The depth of X is 25, and the new price is 100.

```
evaluate()   -> {"ann=closed", "bob=closed"}
cash("ann")  -> 1900
cash("bob")  -> 1700
price("X")   -> 92
```

- Round 1: `ann` has an equity of 1,900 at a value of 10,000. This is 19 %, so the account is closed. `bob` has 21 % and stays open. We sold 100 pieces, and 100 / 25 is 4, so the price falls to 96.
- Round 2: `bob` now has an equity of 1,700 at a value of 9,600. This is 17.7 %, so this account is closed too. The price falls to 92.
- Round 3: there is nobody left.

# What I will ask

- Why do we sell in rounds, and not one account after the other?
- Is it certain that the rounds end at some point?
