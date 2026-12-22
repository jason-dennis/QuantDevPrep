import math

import numpy as np
from qdp_test import check, check_close, check_raises
from regression import rolling_beta


def test_example():
    check_close(rolling_beta([1, 2, 3, 4], [2, 4, 5, 5], 3), [math.nan, math.nan, 1.5, 0.5])


def test_bad_parameters():
    check_raises(ValueError, rolling_beta, [1, 2], [1, 2, 3], 2)
    check_raises(ValueError, rolling_beta, [1, 2], [1, 2], 1)


def test_a_million_points():
    rng = np.random.default_rng(1)
    x = rng.normal(0, 1, 1_000_000)
    result = rolling_beta(x, 2 * x + rng.normal(0, 1, 1_000_000), 5_000)
    check(np.isnan(result).sum() == 4_999)
    check(abs(np.nanmean(result) - 2) < 0.01)
