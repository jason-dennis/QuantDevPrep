import numpy as np
from qdp_test import check_close, check_raises
from regression import fit


def test_example():
    result = fit(np.array([[0.0], [1.0], [2.0]]), np.array([0.0, 0.0, 3.0]))
    check_close(result.coefficients, [-0.5, 1.5])
    check_close(result.std_errors, [1.118034, 0.866025], 1e-6)
    check_close(result.t_values, [-0.447214, 1.732051], 1e-6)
    check_close(result.r_squared, 0.75)


def test_dependent_columns():
    x = np.arange(10.0)
    y = x ** 2
    check_raises(ValueError, fit, np.column_stack([x, 2 * x]), y)
    check_raises(ValueError, fit, np.column_stack([x, np.full(10, 7.0)]), y)


def test_wrong_shapes():
    check_raises(ValueError, fit, np.arange(5.0), np.arange(5.0))
    check_raises(ValueError, fit, np.ones((5, 1)), np.arange(4.0))
    check_raises(ValueError, fit, np.array([[1.0], [2.0]]), np.array([1.0, 2.0]))
