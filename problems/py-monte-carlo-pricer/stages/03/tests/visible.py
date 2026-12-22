import numpy as np
from pricer import price_asian_call, price_asian_call_control, price_call, price_call_antithetic
from qdp_test import check, check_close


def test_example():
    result = price_call_antithetic(100, 100, 0.0, 0.2, 1.0, np.array([0.0, 1.0]))
    check_close((result.price, result.error), (4.930434, 4.930434), 1e-4)


def test_both_are_better_than_before():
    rng = np.random.default_rng(1)
    z = rng.standard_normal(100_000)
    better = price_call_antithetic(100, 100, 0.05, 0.2, 1.0, z)
    check(better.error < 0.6 * price_call(100, 100, 0.05, 0.2, 1.0, z).error)
    check(abs(better.price - 10.450584) < 4 * better.error)

    paths = rng.standard_normal((20_000, 50))
    better = price_asian_call_control(100, 100, 0.05, 0.2, 1.0, paths)
    simple = price_asian_call(100, 100, 0.05, 0.2, 1.0, paths)
    check(better.error < 0.7 * simple.error)
    check(abs(better.price - simple.price) < 4 * simple.error)
