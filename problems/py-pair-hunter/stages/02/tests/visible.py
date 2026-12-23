import math

import pandas as pd
from pairs import z_scores
from qdp_test import check, check_close

DAYS = pd.date_range("2026-03-02", periods=6)


def test_example():
    x = pd.Series([1.0, 2.0, 3.0, 4.0], index=DAYS[:4])
    y = pd.Series([1.0, 3.0, 2.0, 5.0], index=DAYS[:4])
    check_close(z_scores(x, y, 3), [math.nan] * 3 + [2 / math.sqrt(1.5)])


def test_perfect_line():
    x = pd.Series([1.0, 2.0, 3.0, 4.0, 5.0, 6.0], index=DAYS)
    check(z_scores(x, 2 * x + 1, 3).isna().all())
    check(z_scores(x * 0 + 1, x, 3).isna().all())
