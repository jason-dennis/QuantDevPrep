import math

import pandas as pd
from qdp_test import check_close
from sharpe import sharpe_ratio


def test_example():
    check_close(sharpe_ratio(pd.Series([0.01, 0.03])), 22.449944, 1e-6)
    check_close(sharpe_ratio(pd.Series([0.01, 0.03]), 0.252), 21.327447, 1e-6)


def test_equal_returns():
    check_close(sharpe_ratio(pd.Series([0.01, 0.01, 0.01])), math.nan)


def test_missing_returns():
    check_close(sharpe_ratio(pd.Series([math.nan, 0.01, math.nan, 0.03])), 22.449944, 1e-6)
    check_close(sharpe_ratio(pd.Series([math.nan, 0.01])), math.nan)
