import math

import pandas as pd
from factor_report import factor_report, turnover
from qdp_test import check_close, check_eq

DAYS = [pd.Timestamp(2026, 3, d) for d in (2, 3, 4, 9)]


def days_with_best(*groups):
    """Ten shares per day in a sector each. The signal of the best ones is 1, and of the others 0."""
    rows = []
    for day, best in zip(DAYS, groups):
        for symbol in "ABCDEFGHIJ" if len(best) == 2 else "ABCDEFGHIJKLMNO":
            rows.append((day, symbol, "all", 1.0 if symbol in best else 0.0, 0.01))
    return pd.DataFrame(rows, columns=["date", "symbol", "sector", "signal", "next_return"])


def test_example():
    data = days_with_best("AB", "BC", "BC", "DEF")
    result = turnover(data)
    check_close(result, [math.nan, 0.5, 0.0, 1.0])
    check_eq(list(result.index), DAYS)
    check_eq(list(factor_report(data)["shares"]), [10, 10, 10, 15])
