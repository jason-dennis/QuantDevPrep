import math

import pandas as pd
from pairs import pair_profit, positions
from qdp_test import check_close, check_eq


def test_example():
    z = pd.Series([0, 2.1, 1.0, math.nan, 0.4, -2.0, -0.6, 2.5], index=list("abcdefgh"))
    result = positions(z, 2, 0.5)
    check_eq(list(result), [0, -1, -1, -1, 0, 1, 1, -1])
    check_eq(list(result.index), list("abcdefgh"))


def test_profit():
    days = pd.date_range("2026-03-02", periods=6)
    x = pd.Series([1.0, 2.0, 3.0, 4.0, 5.0, 5.0], index=days)
    y = pd.Series([1.0, 3.0, 2.0, 5.0, 4.0, 3.5], index=days)
    # z is 1.633 on the fourth day, so we sell with beta 0.5 and hold it on the fifth day.
    check_close(pair_profit(x, y, 3, 1.5, 0.5).iloc[:5], [0, 0, 0, 0, 1.5])
