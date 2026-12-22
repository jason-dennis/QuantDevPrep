# The story

A researcher has an idea: shares with a high value of some number, the signal, will rise more than others. The function `factor_report` tests such an idea. For every day, it compares the shares with the highest signals with the ones with the lowest signals. The result is right, but the researcher wrote it in a hurry, with loops over single rows. For 10 years of data, it runs for hours.

# What the code does

`data` is a DataFrame. Each row is one share on one day, with the columns:

- `date`: the day, a pandas timestamp.
- `symbol`: the name of the share. Every symbol appears at most once per day.
- `sector`: the industry of the company, a text.
- `signal`: the number that we want to test.
- `next_return`: the return of the share on the following day.

For every day, the function does this:

- For each share, it calculates the adjusted signal: the signal minus the average signal of all shares of the same sector on the same day.
- It sorts the shares by the adjusted signal, from small to large. If two are equal, they are sorted by symbol.
- It takes a fifth of the shares from both ends. The number is the number of shares divided by 5 and rounded down, but at least 1.
- The spread is the average `next_return` of the shares with the highest adjusted signals, minus the average of the ones with the lowest.

The result is a DataFrame. The index has the days in rising order. The column `shares` is the number of shares on this day, and `spread` is the number from the last step.

# What to do

- Write `factor_report(data)` again. It has to return the same result, with a difference of at most 1e-9.
- 500,000 rows take a few seconds at most.
- `data` can have any order, is never empty and has no missing values. It must not be changed.

The small tests already pass with the old code. The big one does not, because it is stopped after 10 seconds.

# Example

```
date     symbol  sector  signal  next_return
March 2  A       tech         4         0.05
March 2  B       tech         2         0.01
March 2  C       oil          9         0.02
March 2  D       oil         10        -0.01
```

The averages are 3 for tech and 9.5 for oil. So the adjusted signals are 1, -1, -0.5 and 0.5. There are 4 shares, so the groups have one share each. The highest is A, and the lowest is B. The spread is 0.05 - 0.01 = 0.04.

# What I look at

The tests only check the results and the time. In an interview, I also read the code: can I find the four steps from above in it?

# What I will ask

- How does the time of the old code grow with the number of rows?
- Why do we subtract the average of the sector?
