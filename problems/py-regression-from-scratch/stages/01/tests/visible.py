import math

from qdp_test import check_close, check_raises
from regression import fit_line


def test_example():
    check_close(fit_line([1, 2, 3, 4], [3, 5, 7, 9]), (1.0, 2.0))
    check_close(fit_line([0, 1, 2], [0, 0, 3]), (-0.5, 1.5))


def test_missing_values():
    check_close(fit_line([1, math.nan, 2, 3, 50], [3, 100, 5, 7, math.nan]), (1.0, 2.0))


def test_no_best_line():
    check_raises(ValueError, fit_line, [1, 1, 1], [1, 2, 3])
    check_raises(ValueError, fit_line, [1, 2], [1, 2, 3])
    check_raises(ValueError, fit_line, [1], [1])
