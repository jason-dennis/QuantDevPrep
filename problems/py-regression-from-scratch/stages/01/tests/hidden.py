import math

import numpy as np
from qdp_test import check, check_close, check_raises
from regression import fit_line


def test_large_numbers():
    x = 1e9 + np.arange(10.0)
    intercept, slope = fit_line(x, 3 * (x - 1e9) + 5)
    check_close(slope, 3.0, 1e-6)
    check_close(intercept + slope * 1e9, 5.0, 1e-4)


def test_compare_with_numpy():
    rng = np.random.default_rng(1)
    x = rng.normal(2, 3, 500)
    y = 0.3 * x + rng.normal(0, 1, 500)
    slope, intercept = np.polyfit(x, y, 1)
    check_close(fit_line(x, y), (float(intercept), float(slope)))


def test_not_enough_points_without_nan():
    check_raises(ValueError, fit_line, [], [])
    check_raises(ValueError, fit_line, [1, 2, math.nan], [math.nan, 2, 3])
    check_raises(ValueError, fit_line, [4, 4, 5], [1, 2, math.nan])


def test_inputs_are_not_changed_and_result_is_float():
    x, y = np.array([1.0, 2.0, 4.0]), np.array([1.0, 0.0, 3.0])
    result = fit_line(x, y)
    check(all(type(v) is float for v in result))
    check_close(x, [1, 2, 4])
    check_close(y, [1, 0, 3])
