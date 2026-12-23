# The story

A trader believes that prices repeat themselves. A program compares the last days with all earlier periods of the same length. The absolute prices do not matter, only the shape: a rise from 10 to 11 and back looks the same as a rise from 200 to 220 and back.

The program is right, but nobody can wait for it. For a few thousand days, it runs for hours.

# What is already there

The file has a working function `distances(prices, length)`. This is what it does:

- `prices` is a list or an array of numbers. `length` is the number of days in one period, at least 2.
- For each period of `length` neighboring days, beginning with the first one, it calculates how different this period is from the last period. The last element of the result compares the last period with itself.
- To compare shapes, each period is normalized first: subtract the mean of the period from each price, then divide by the standard deviation of the period. If all prices of a period are equal, all its normalized values are 0.
- The difference between two periods is the square root of the sum of all (a - b)², where a and b are the normalized values of the same day in both periods.

# What to build

- `distances(prices, length)` with the same result, but fast. It returns a normal Python list of floats.

# The rules

- The results may differ from the old ones by a rounding error of up to 1e-6.
- 200,000 prices with a length of 50 take less than about 2 seconds.
- If there are fewer than `length` prices, the list is empty. If `length` is smaller than 2, raise `ValueError`.
- `prices` does not change.

# Example

```
distances([1, 2, 1, 5, 5, 5, 10, 20, 10], 3)
    -> [0.0, 3.1875, 1.7321, 1.7321, 3.0, 2.6709, 0.0]
```

The first period 1, 2, 1 has exactly the same shape as the last one 10, 20, 10. The period 5, 5, 5 has no shape.

# What I will ask

- How often does the old code calculate the same thing? Say it with a formula.
- You did not get a profiler. How did you find out what is slow?
