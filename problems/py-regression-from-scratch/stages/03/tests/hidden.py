import numpy as np
from qdp_test import check, check_close
from regression import fit_line, rolling_beta


def test_same_as_single_lines():
    rng = np.random.default_rng(2)
    x = rng.normal(0, 1, 150)
    y = 0.7 * x + rng.normal(0, 1, 150)
    for window in (2, 5, 60, 150):
        result = rolling_beta(x, y, window)
        expected = [np.nan] * (window - 1) + [fit_line(x[i + 1 - window:i + 1], y[i + 1 - window:i + 1])[1]
                                              for i in range(window - 1, 150)]
        check_close(result, expected, 1e-6)


def test_large_prices():
    rng = np.random.default_rng(3)
    x = 10_000 + rng.normal(0, 1, 200_000)
    y = 20_000 + 1.5 * (x - 10_000) + rng.normal(0, 0.1, 200_000)
    result = rolling_beta(x, y, 50)
    for i in (49, 50, 1_000, 123_456, 199_999):
        check_close(float(result[i]), fit_line(x[i - 49:i + 1], y[i - 49:i + 1])[1], 1e-6)


def test_short_history():
    check(np.isnan(rolling_beta([1.0, 2.0], [1.0, 2.0], 3)).all())
    check(len(rolling_beta([], [], 3)) == 0)
