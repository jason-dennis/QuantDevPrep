# The story

Our clients buy shares, and we lend them a part of the money. As long as prices rise, everybody is happy. When prices fall, the shares may no longer be worth enough to pay us back. So we have to watch every account.

# Words used here

- An account has a name, an amount of cash and positions. If the client has borrowed money, the cash is negative.
- A symbol is the short name of a share, for example `X`. A position is how many pieces of one symbol an account has.
- The value of an account is the sum of quantity times price over all its positions.
- The equity of an account is its cash plus its value. This is what is left for the client after paying us back.

# The status of an account

Check these cases in this order:

- `critical`: the equity is less than 20 % of the value.
- `warning`: the equity is less than 30 % of the value.
- `ok`: everything else.

At exactly 20 %, the status is `warning`. At exactly 30 %, it is `ok`. The same comparison is used if the value is 0. So an account without positions is `critical` if its cash is negative, and `ok` otherwise.

# What to build

- `open_account(account, cash)` creates an account. `account` is its name, and `cash` is its cash in cents. It has no positions. If the account already exists, only its cash is replaced, and its positions stay.
- `set_position(account, symbol, quantity)` sets how many pieces of `symbol` the account has. This replaces the old number, it is not added to it. With 0, the position is gone. It does not change the cash.
- `set_price(symbol, price)` tells the desk a new price for one piece, in cents. The price does not count immediately, only from the next `evaluate` on. If there are several new prices for the same symbol before that, only the last one counts.
- `evaluate()` first applies all new prices and then calculates the status of the accounts. It returns the accounts whose status is different from the last `evaluate`. Each entry has the form `account=status`, for example `ann=warning`, and the list is ordered by the name of the account. If nothing is different, it is empty.

# The rules

- A new account counts as `ok` before its first `evaluate`. So it is only in the result if its first status is something else.
- If a status changes and then changes back before the next `evaluate`, this is no difference.
- A symbol that never got a price has the price 0.
- Quantities and prices are never negative. `set_position` is only called for an account that exists.
- Every amount fits into 64 bits, also multiplied by 100. Compare only whole numbers, without `double`.

# Example

```
open_account("ann", -7500);
set_position("ann", "X", 100);
set_price("X", 100);
evaluate()   -> {"ann=warning"}
set_price("X", 90);
set_price("X", 120);
evaluate()   -> {"ann=ok"}
evaluate()   -> {}
```

At the price 100, the value is 10,000 and the equity is 2,500. This is 25 %. At the price 120, the value is 12,000 and the equity is 4,500. This is 37.5 %. The price 90 never counts, because 120 came before the next `evaluate`.

# What I will ask

- Why do we compare whole numbers and not percentages?
- Why does `set_price` not check the accounts immediately?
