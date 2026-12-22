import math

import pandas as pd
from price_table import daily_returns
from qdp_test import check_close, check_raises

NAN = math.nan
TABLE = pd.DataFrame({"A": [100, NAN, NAN, 110, 121]}, index=pd.bdate_range("2026-03-02", periods=5))


def test_example():
    check_close(daily_returns(TABLE)["A"], [NAN, NAN, NAN, NAN, 0.1])
    check_close(daily_returns(TABLE, 1)["A"], [NAN, NAN, NAN, NAN, 0.1])
    check_close(daily_returns(TABLE, 2)["A"], [NAN, NAN, NAN, 0.1, 0.1])


def test_negative_gap():
    check_raises(ValueError, daily_returns, TABLE, -1)
