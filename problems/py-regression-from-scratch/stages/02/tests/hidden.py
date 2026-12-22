import numpy as np
from qdp_test import check_close, check_raises
from regression import fit


def textbook(X, y):
    A = np.column_stack([np.ones(len(X)), X])
    inverse = np.linalg.inv(A.T @ A)
    b = inverse @ A.T @ y
    e = y - A @ b
    errors = np.sqrt(e @ e / (len(y) - A.shape[1]) * np.diag(inverse))
    return b, errors, 1 - e @ e / ((y - y.mean()) @ (y - y.mean()))


def test_compare_with_the_formula():
    rng = np.random.default_rng(2)
    for inputs in (1, 2, 6):
        X = rng.normal(1, 2, (80, inputs))
        y = 3 + X @ rng.normal(0, 1, inputs) + rng.normal(0, 0.5, 80)
        b, errors, r = textbook(X, y)
        result = fit(X, y)
        check_close(result.coefficients, b, 1e-8)
        check_close(result.std_errors, errors, 1e-8)
        check_close(result.t_values, b / errors, 1e-6)
        check_close(result.r_squared, float(r), 1e-8)


def test_very_different_sizes():
    rng = np.random.default_rng(3)
    X = rng.normal(0, 1, (200, 3))
    y = 1 + X @ np.array([2.0, -1.0, 0.5]) + rng.normal(0, 0.1, 200)
    sizes = np.array([1e-6, 1.0, 1e7])
    normal, scaled = fit(X, y), fit(X * sizes, y)
    check_close(scaled.coefficients[1:] * sizes, normal.coefficients[1:], 1e-7)
    check_close(scaled.t_values, normal.t_values, 1e-4)
    check_close(scaled.r_squared, normal.r_squared, 1e-8)


def test_a_column_that_is_the_sum_of_two_others():
    X = np.random.default_rng(4).normal(0, 1, (50, 2))
    check_raises(ValueError, fit, np.column_stack([X, X[:, 0] + X[:, 1]]), X[:, 0] ** 2)
    check_raises(ValueError, fit, np.column_stack([X, np.zeros(50)]), X[:, 0] ** 2)


def test_dependent_columns_of_any_size():
    X = np.random.default_rng(4).normal(0, 1, (50, 2))
    for size in (1e-9, 1e9):
        table = np.column_stack([X, X[:, 0] - 3 * X[:, 1]]) * size
        check_raises(ValueError, fit, table, X[:, 0] ** 2)
    # Small numbers alone are not a problem.
    check_close(fit(X * 1e-12, X[:, 0]).r_squared, 1.0, 1e-6)


def test_many_rows():
    rng = np.random.default_rng(5)
    X = rng.normal(0, 1, (1_000_000, 5))
    y = X @ np.array([1.0, 2.0, 3.0, 4.0, 5.0]) + rng.normal(0, 1, 1_000_000)
    check_close(fit(X, y).coefficients, [0, 1, 2, 3, 4, 5], 0.01)
