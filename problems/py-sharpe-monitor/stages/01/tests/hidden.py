import math
import statistics

import numpy as np
import pandas as pd
from qdp_test import check, check_close
from sharpe import sharpe_ratio


def test_no_returns():
    check_close(sharpe_ratio(pd.Series([], dtype=float)), math.nan)
    check_close(sharpe_ratio(pd.Series([math.nan] * 5)), math.nan)


def test_many_equal_returns():
    for value in (0.1, 0.01, 0.0, -0.007, 1 / 3):
        check_close(sharpe_ratio(pd.Series([value] * 1_001)), math.nan)


def test_compare_with_the_formula():
    rng = np.random.default_rng(1)
    values = rng.normal(0.0005, 0.02, 500).tolist()
    expected = (statistics.fmean(values) - 0.04 / 252) / statistics.stdev(values) * math.sqrt(252)
    result = sharpe_ratio(pd.Series(values), 0.04)
    check(isinstance(result, float))
    check_close(result, expected)


def test_input_is_not_changed():
    returns = pd.Series([0.01, math.nan, 0.03])
    sharpe_ratio(returns, 0.02)
    check_close(returns, [0.01, math.nan, 0.03])
