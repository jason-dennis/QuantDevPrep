# The story

The best customers get a present at the end of the year. The company wants to know who has paid the most.

# What to build

- `top(time, count)` returns a list of up to `count` texts of the form `name(amount)`. `amount` is the sum of everything that this customer has paid so far. The customer who has paid the most comes first. If several have paid the same, they are in alphabetical order. `count` is at least 0.

# The rules

- Only successful calls of `pay` count. Money that was only added does not count.
- Customers who have not paid anything are also in the list, with 0.

# Example

```
ann has paid 200 and 100, cat 300, bob nothing

w.top(9, 2)   -> ["ann(300)", "cat(300)"]
w.top(9, 5)   -> ["ann(300)", "cat(300)", "bob(0)"]
```

# What I will ask

There are ten million customers, and you need only the best ten. How do you avoid sorting all of them?
