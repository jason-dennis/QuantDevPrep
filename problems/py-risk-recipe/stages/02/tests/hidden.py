import numpy as np
import pandas as pd
from qdp_test import check, check_close, check_eq
from risk import covariance, is_possible, repair


def test_real_matrices_are_possible():
    # Fewer days than shares: many eigenvalues are 0, and rounding makes some of them negative.
    returns = pd.DataFrame(np.random.default_rng(1).normal(0, 1000, (10, 60)))
    check(is_possible(covariance(returns, 20)))
    check(is_possible(covariance(returns * 1e-9, 20)))
    check(is_possible(pd.DataFrame()))
    check(is_possible(pd.DataFrame([[0.0]])))
    check(not is_possible(pd.DataFrame([[-1.0]])))
    check(not is_possible(pd.DataFrame([[1e-12, 2e-12], [2e-12, 1e-12]])))


def test_good_matrices_do_not_change():
    good = pd.DataFrame([[1, 0.3], [0.3, 1]], index=["x", "y"], columns=["x", "y"])
    check_close(repair(good).to_numpy(), good.to_numpy(), 1e-12)


def test_random_tables():
    rng = np.random.default_rng(4)
    for n in (2, 5, 30):
        for smallest in (0.0, 0.05):
            values = rng.uniform(-1, 1, (n, n))
            values = (values + values.T) / 2
            np.fill_diagonal(values, 1.0)
            table = pd.DataFrame(values)
            result = repair(table, smallest)
            check(is_possible(result))
            check_eq(list(np.diag(result)), [1.0] * n)
            check((result.to_numpy() == result.to_numpy().T).all())
            if smallest:
                check(np.linalg.eigvalsh(result).min() > 0.001)
            check_close(np.diag(table), [1.0] * n)
