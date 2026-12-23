import math

import pandas as pd
from pairs import fit_line
from qdp_test import check, check_close

DAYS = pd.date_range("2026-03-02", periods=5)


def test_example():
    x = pd.Series([1, 2, math.nan, 4], index=DAYS[:4])
    y = pd.Series([5, 7, 8, 11, 99], index=DAYS)
    check_close(fit_line(x, y), (3.0, 2.0))


def test_not_enough_days():
    one = pd.Series([1.0], index=DAYS[:1])
    check(all(math.isnan(v) for v in fit_line(one, one)))
    same = pd.Series([2.0] * 5, index=DAYS)
    check(all(math.isnan(v) for v in fit_line(same, same)))
