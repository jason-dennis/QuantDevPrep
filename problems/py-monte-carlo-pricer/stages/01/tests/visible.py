import numpy as np
from pricer import price_call
from qdp_test import check, check_close


def test_example():
    result = price_call(100, 100, 0.0, 0.2, 1.0, np.array([-1.0, 0.0, 1.0]))
    check_close((result.price, result.error), (6.573912, 6.573912), 1e-5)


def test_close_to_the_exact_price():
    normals = np.random.default_rng(1).standard_normal(1_000_000)
    result = price_call(100, 105, 0.05, 0.2, 1.0, normals)
    check(abs(result.price - 8.021352) < 4 * result.error)
    check(0.01 < result.error < 0.02)
