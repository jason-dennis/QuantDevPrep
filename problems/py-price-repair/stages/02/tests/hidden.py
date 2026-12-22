import math

import numpy as np
import pandas as pd
from price_table import daily_returns
from qdp_test import check_eq, check_frame

NAN = math.nan


def test_compare_with_a_loop():
    rng = np.random.default_rng(2)
    values = rng.uniform(50, 150, (80, 6))
    values[rng.random((80, 6)) < 0.45] = NAN
    table = pd.DataFrame(values, index=pd.bdate_range("2026-01-01", periods=80), columns=list("ABCDEF"))
    copy = table.copy()
    for gap in (0, 1, 2, 5, 100):
        expected = np.full(values.shape, NAN)
        for c in range(6):
            last = None
            for r in range(80):
                if math.isnan(values[r, c]):
                    continue
                if last is not None and r - last - 1 <= gap:
                    expected[r, c] = values[r, c] / values[last, c] - 1
                last = r
        check_frame(daily_returns(table, gap), pd.DataFrame(expected, index=table.index, columns=table.columns))
    check_frame(table, copy)


def test_no_prices_at_all():
    table = pd.DataFrame({"A": [NAN, NAN], "B": [NAN, 1.0]}, index=pd.bdate_range("2026-03-02", periods=2))
    check_eq(int(daily_returns(table, 3).notna().sum().sum()), 0)
