# The story

With 3,000 days, everything is fine. But now the trader has prices for each minute: 20,000 of them. A table that compares all periods with all periods has 400 million numbers. That is 3 gigabytes, and the program needs several of them. The computer is not amused.

# What changes

- `twins(prices, length)` has the same result as before, but needs much less memory. You can add more parameters with default values if you like.

# The rules

- For 20,000 prices with a length of 20, your function never uses more than 300 MB at the same moment, and it takes less than about 8 seconds.
- For small inputs, it should not be slower than before.
- Everything else is as in stage 2.

# Example

```
prices = 20,000 random prices
twins(prices, 20)
    -> 19,981 numbers, after a few seconds
```

# What I will ask

- What happens to the time and to the memory if you change the size of a block? What is the best size?
- How would you use several processor cores?
