import numpy as np
import pandas as pd
from qdp_test import check, check_close, check_eq
from risk import covariance, risk_shares, safest_mix, volatility


def example(seed, n):
    rng = np.random.default_rng(seed)
    returns = pd.DataFrame(rng.normal(0, 1, (200, n)) + rng.normal(0, 1, (200, 1)), columns=[f"s{i}" for i in range(n)])
    return rng, covariance(returns * rng.uniform(0.5, 3, n), 60)


def test_nothing_is_safer():
    rng, matrix = example(1, 6)
    best = safest_mix(matrix)
    check_close(best.sum(), 1.0)
    check(best.min() < 0)
    for _ in range(300):
        change = rng.normal(0, 0.1, 6)
        other = best + change - change.mean()
        check(volatility(other, matrix) >= volatility(best, matrix) - 1e-12)


def test_shares_of_the_safest_mix_are_its_weights():
    _, matrix = example(2, 5)
    best = safest_mix(matrix)
    check_close(dict(risk_shares(best, matrix)), dict(best), 1e-8)


def test_order_of_the_names():
    rng, matrix = example(3, 5)
    weights = pd.Series(rng.uniform(0, 1, 5), index=matrix.index)
    mixed = weights.sample(frac=1, random_state=3)
    check_close(volatility(mixed, matrix), volatility(weights, matrix))
    shares = risk_shares(mixed, matrix)
    check_eq(list(shares.index), list(matrix.index))
    check_close(shares.sum(), 1.0)


def test_mix_without_risk():
    same = pd.DataFrame([[0.3, 0.3], [0.3, 0.3]], index=["A", "B"], columns=["A", "B"])
    check_close(volatility(pd.Series({"A": 1.1, "B": -1.1}), same), 0.0, 1e-7)
