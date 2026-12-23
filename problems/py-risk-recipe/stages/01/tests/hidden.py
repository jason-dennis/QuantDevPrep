import numpy as np
import pandas as pd
from qdp_test import check, check_close, check_eq
from risk import covariance


def test_very_long_half_life():
    returns = pd.DataFrame(np.random.default_rng(1).normal(0, 1, (300, 4)), columns=list("abcd"))
    check_close(covariance(returns, 1e12).to_numpy(), returns.cov(ddof=0).to_numpy(), 1e-9)


def test_compare_with_a_loop():
    rng = np.random.default_rng(2)
    returns = pd.DataFrame(rng.normal(0, 1, (40, 3)), index=pd.date_range("2026-01-01", periods=40))
    returns.iloc[[3, 17], 1] = np.nan
    before = returns.copy()
    rows = [list(row) for row in returns.to_numpy() if not np.isnan(row).any()]
    weights = [0.5 ** ((len(rows) - 1 - i) / 7.5) for i in range(len(rows))]
    total = sum(weights)
    means = [sum(w * r[k] for w, r in zip(weights, rows)) / total for k in range(3)]
    expected = [[sum(w * (r[i] - means[i]) * (r[j] - means[j]) for w, r in zip(weights, rows)) / total
                 for j in range(3)] for i in range(3)]
    check_close(covariance(returns, 7.5).to_numpy(), expected)
    check(returns.equals(before))


def test_many_shares():
    returns = pd.DataFrame(np.random.default_rng(3).normal(0, 1, (2000, 500)))
    result = covariance(returns, 100)
    check_eq(result.shape, (500, 500))
    check((result.to_numpy() == result.to_numpy().T).all())
