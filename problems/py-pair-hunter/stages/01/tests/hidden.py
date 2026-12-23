import math

import numpy as np
import pandas as pd
from pairs import fit_line
from qdp_test import check, check_close, check_eq


def test_compare_with_numpy():
    rng = np.random.default_rng(1)
    for n in (2, 3, 10, 500):
        days = pd.date_range("2020-01-01", periods=n)
        x = pd.Series(rng.normal(100, 5, n), index=days)
        y = 3 - 1.5 * x + rng.normal(0, 2, n)
        beta, alpha = np.polyfit(x, y, 1)
        check_close(fit_line(x, y.sample(frac=1, random_state=1)), (alpha, beta), 1e-6)


def test_large_prices():
    days = pd.date_range("2020-01-01", periods=6)
    x = pd.Series([1e6, 1e6 + 0.01, 1e6 + 0.02, 1e6 + 0.03, 1e6 + 0.04, 1e6 + 0.05], index=days)
    check_close(fit_line(x, 2 * (x - 1e6) + 5)[1], 2.0, 1e-6)


def test_no_common_days_and_types():
    a = pd.Series([1.0, 2.0], index=pd.date_range("2020-01-01", periods=2))
    b = pd.Series([1.0, 2.0], index=pd.date_range("2021-01-01", periods=2))
    check(all(math.isnan(v) for v in fit_line(a, b)))
    result = fit_line(a, a)
    check_eq([type(v) for v in result], [float, float])
    check_eq(len(a), 2)
