In reality, the machine only has the coins that are inside it. If it cannot give the correct change, it must not sell.

# What to build

Add two methods to `VendingMachine`, and one value to `Status`:

- `void add_coins(int coin, int count)` puts `count` coins of one type into the machine. It throws `std::invalid_argument` if the machine does not know this coin or if the count is negative.
- `int coin_count(int coin) const` is how many coins of this type belong to the machine.
- `Status::ExactChangeOnly` is the new result of `select` if the correct change is not possible.

# Whose coins are they?

- A new machine has no coins.
- Coins from `add_coins` belong to the machine.
- Coins from `insert` still belong to the customer. `coin_count` does not count them, and `cancel` gives them back.
- When a product is sold, the inserted coins first become coins of the machine. Then the change is paid from all coins of the machine. So the change may contain coins that this customer has just inserted.

# What changes in select()

- The change can only use coins that are there. It still uses as few coins as possible. If several ways need the same number of coins, any of them is fine.
- If no combination of the coins gives exactly the right change, the result is `ExactChangeOnly` and nothing changes: the balance, the coins and the pieces in the slot stay as they are. This check comes last, after `NotEnoughMoney`.

# Example

```
m.load("A1", "Tea", 140, 1);
m.add_coins(50, 1);
m.add_coins(20, 3);
m.insert(200);
m.select("A1")     -> Sold, "Tea", change 20, 20, 20
m.coin_count(20)   -> 0
m.coin_count(50)   -> 1
m.coin_count(200)  -> 1
```

The change is 60. If you start with the 50, another 10 is missing, and there is no such coin. Look at this example carefully before you reuse the code from stage 1.

Without the three 20s, the result would be `ExactChangeOnly`, and the customer would still have a balance of 200.
