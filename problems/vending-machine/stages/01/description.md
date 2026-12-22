A customer inserts coins and then chooses a slot such as "A1".

# What I need

- `load(slot, product, price, count)` fills a slot and replaces what was there. It throws `std::invalid_argument` if the price is not positive, not a multiple of 5, or if the count is negative.
- `insert(coin)` accepts 5, 10, 20, 50, 100 and 200. Anything else returns `false` and is not counted.
- `balance()` is the money inserted since the last sale or cancel.
- `select(slot)` tries to sell one product. Check in this order: `UnknownSlot`, `SoldOut`, `NotEnoughMoney`. If it fails, the money stays in the machine and the customer can choose again.
- A successful sale returns the product and all remaining money, using as few coins as possible. The balance is 0 afterwards. For now, the machine has an unlimited number of every coin.
- `cancel()` returns exactly the inserted coins, in the order they were inserted.

# Example

```
m.load("A1", "Water", 130, 5);
m.insert(200);
m.select("A1")  -> Sold, "Water", change 50 + 20
```
