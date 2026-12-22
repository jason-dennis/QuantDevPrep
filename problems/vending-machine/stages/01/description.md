Write the class `VendingMachine`. A customer inserts coins and then chooses a slot, such as "A1". A slot holds several pieces of one product. The machine gives out one piece and the change.

All amounts are in cents.

# What to build

- `load(slot, product, price, count)` fills a slot. `slot` is its name, `product` is what it contains, `price` is the price of one piece, and `count` is how many pieces there are. If the slot was already in use, the new values replace all the old ones. It throws `std::invalid_argument` if the price is not positive, if the price is not a multiple of 5, or if the count is negative. A count of 0 is allowed.
- `insert(coin)` takes one coin. The machine knows the coins 5, 10, 20, 50, 100 and 200. For these it returns `true` and adds the coin to the balance. For any other value it returns `false` and nothing changes.
- `balance()` is the value of all coins inserted since the last sale or `cancel`.
- `select(slot)` tries to sell one piece from this slot. The result is described below.
- `cancel()` gives back exactly the coins that were inserted, in the order in which they were inserted. The balance is 0 afterwards. Without inserted coins, the list is empty.

# What select() returns

A `Sale` with a status. Check these cases in this order:

- `UnknownSlot`: this slot was never loaded.
- `SoldOut`: the slot has no pieces left.
- `NotEnoughMoney`: the balance is lower than the price.
- `Sold`: everything is fine.

If the status is not `Sold`, then `product` and `change` are empty and nothing else changes. The money stays in the machine, so the customer can choose another slot, insert more coins or cancel.

If the status is `Sold`:

- `product` is the name of the product, and the slot has one piece less.
- `change` is a list of coins with the total value of balance minus price. It uses as few coins as possible, and their order is not important. If there is nothing to give back, it is empty.
- The balance is 0 afterwards.

In this stage, the machine has an unlimited number of every coin for the change.

# Example

```
m.load("A1", "Water", 130, 5);
m.insert(200)   -> true
// there is no such coin
m.insert(25)    -> false
m.balance()     -> 200
// the 200 cents stay in the machine
m.select("B9")  -> UnknownSlot
m.select("A1")  -> Sold, "Water", change 50 and 20
m.balance()     -> 0
```
