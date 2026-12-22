# The story

Every evening, our clients get a report. One number in it comes from the function `report`. It gets a list of prices, one for every minute of the day, and returns a whole number. The person who wrote it has left the company. There are no comments, and the names say nothing.

With today's amount of data, the function needs hours. We want to replace it. But the clients compare the numbers with old reports, so the result must be exactly the same.

# What to do

- First, read the old code and try it with small lists. Explain in one sentence what the number means. This is a part of the exercise, so I do not tell you here. The first hint helps you to find it.
- Then write `report(prices)` again. `prices` is a list of whole numbers, and the result is an `int`.
- You can change the type of the parameter, for example to `const std::vector<int>&`. A call such as `report({1, 2})` still has to work.
- You can add other functions, and you can throw away everything from the old code.

# The rules

- For every list, the result is the same as with the old code. This includes the empty list, lists with equal prices, and the smallest and largest possible `int`.
- A list with one million prices takes less than a second, also if the prices always fall or are all the same.

The small tests already pass with the old code. The big ones do not, because they are stopped after 10 seconds.

# Example

These are results of the old code:

```
report({})            -> -1
report({7})           -> -1
report({1, 2})        -> 1
report({2, 1})        -> -1
report({1, 1, 2})     -> 2
report({5, 1, 2, 9})  -> 3
```

# What I look at

The tests only check the results and the time. In an interview, I also want to see:

- Did you write tests for the old code before you changed anything?
- Can a new colleague understand your version immediately?
- Is everything gone that nobody needs?

# What I will ask

- Which lines of the old code have no effect at all?
- How many steps does the old code need for `n` prices? And yours?
