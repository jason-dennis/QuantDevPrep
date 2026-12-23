# The story

The boss wants to know: what happens if the correlations change in a crisis? So somebody opens the correlation table and types in new numbers. But not every table is possible. If A moves exactly like B, and B exactly like C, then A cannot move against C. With such a table, the risk of some mixes becomes negative, and the program calculates nonsense.

# What to build

- `is_possible(matrix)` returns whether a DataFrame can be a covariance or correlation matrix.
- `repair(correlation, smallest=0.0)` returns a possible correlation matrix that is close to the given one.

# When is a matrix possible?

`size` is the largest absolute value in the table.

- It is symmetric: no number differs from its mirror image by more than 1e-9 * `size`.
- No eigenvalue is smaller than -1e-9 * `size`. This is the same as: no mix of shares has a negative variance. The small tolerance is for rounding errors.
- An empty table is possible.

# How to repair a table

- `correlation` is symmetric and has 1 everywhere on its diagonal.
- Calculate the eigenvalues and eigenvectors. Replace all eigenvalues smaller than `smallest` with `smallest`, and put the matrix together again.
- Now the diagonal is not exactly 1 any more. So divide each number by the square root of the two diagonal numbers in its row and its column.
- The result has exactly 1 on the diagonal, is symmetric, and has the same names as before.

`smallest` is at least 0 and smaller than 1.

# Example

```
       A     B     C                    A       B       C
A      1   0.9  -0.9       repair      1     0.5    -0.5
B    0.9     1   0.9        ->       0.5       1     0.5
C   -0.9   0.9     1                -0.5     0.5       1
```

The table on the left has the eigenvalues 1.9, 1.9 and -0.8. The negative one becomes 0.

# What I will ask

- What is the meaning of an eigenvector with a very small eigenvalue for somebody who chooses a mix?
- When would you use a `smallest` that is larger than 0?
