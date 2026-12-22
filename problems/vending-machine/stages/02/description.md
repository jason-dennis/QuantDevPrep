In reality the machine only has the coins that are inside. If it cannot give the correct change, it must not sell.

# What I need

- `add_coins(coin, count)` puts coins into the machine. It throws `std::invalid_argument` for an unknown coin or a negative count.
- `coin_count(coin)` is the number of coins of this type that belong to the machine. Coins that a customer has just inserted belong to the customer until something is sold.
- When a product is sold, the inserted coins become part of the machine. They may already be used for the change of the same sale.
- If the exact change is not possible, `select` returns the new status `ExactChangeOnly` and nothing changes. This is checked last.
- The change still uses as few coins as possible, now with the coins that are available. If there are several ways with the same number of coins, any of them is fine.

# Example

```
coins in the machine: one 50, three 20s
price 140, inserted 200  -> change 60 = 20 + 20 + 20
```

Look at this example carefully before you reuse the code from stage 1.
