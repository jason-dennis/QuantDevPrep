# The story

A share does not only follow the market. Maybe it also follows the oil price and the interest rate. So we want to use several inputs at once. And we need to know if a result is real: a slope of 0.3 means nothing if it could just as well be 0.

# What to build

```
@dataclass(frozen=True)
class Fit:
    coefficients: np.ndarray
    std_errors: np.ndarray
    t_values: np.ndarray
    r_squared: float

def fit(X: np.ndarray, y: np.ndarray) -> Fit
```

- `fit(X, y)` finds the best estimate of the form b0 + b1 * x1 + b2 * x2 + ... It is again the one with the smallest sum of squared errors.

The parameters:

- `X`: a table as a two-dimensional array. It has one row for each point and one column for each input. The column with ones for the intercept is not in it. You have to add it yourself.
- `y`: one number for each row of `X`.

There are no missing values here.

# The result

Let n be the number of rows, and let k be the number of coefficients, including the intercept.

- `coefficients`: k numbers. The first one is the intercept b0, and the others are in the order of the columns of `X`.
- `std_errors`: k numbers, the standard error of each coefficient. First calculate the variance of the errors: the sum of the squared errors, divided by n - k. Let A be the matrix `X` with a column of ones in front. Multiply the variance by the diagonal of the inverse of (A transposed times A). The square roots of these numbers are the standard errors.
- `t_values`: each coefficient divided by its standard error.
- `r_squared`: 1 minus the sum of the squared errors divided by the sum of (y - mean of y) squared.

# When is there no result?

Raise a `ValueError` if

- `X` does not have two dimensions, or the length of `y` is not the number of rows,
- n is not larger than k, or
- the columns are not independent. This means that one of them can be calculated exactly from the others, for example because it is twice another one, or because it is constant like the column of ones.

# The rules

- The inputs can have very different sizes. For example, one column has values around 0.0001 and another one has values around 1,000,000. This is not an error, and the result has to be right.
- The errors are never all 0, and `y` is not constant.
- 1,000,000 rows with 5 inputs take a few seconds at most.
- `fit_line` stays as it is.

# Example

```
X = [[0], [1], [2]],  y = [0, 0, 3]

coefficients  -0.5, 1.5
std_errors     1.118034, 0.866025
t_values      -0.447214, 1.732051
r_squared      0.75
```

The errors are 0.5, -1 and 0.5. The sum of their squares is 1.5, and n - k is 1.

# What I will ask

- The usual formula inverts A transposed times A. Why can this go wrong, and what do you do instead?
- You try 100 different inputs, and 5 of them have a t-value above 2. What do you conclude?
- You add a column with random numbers. What happens to `r_squared`?
