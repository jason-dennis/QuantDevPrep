import math

import numpy as np
import pandas as pd
from qdp_test import check, check_close, check_raises
from sharpe import rolling_sharpe

NAN = math.nan


def test_example():
    result = rolling_sharpe(pd.Series([0.01, 0.03, 0.01, 0.01]), 2)
    check_close(result, [NAN, 22.449944, 22.449944, NAN], 1e-6)


def test_bad_window():
    check_raises(ValueError, rolling_sharpe, pd.Series([0.01, 0.02]), 1)


def test_long_history():
    returns = pd.Series(np.random.default_rng(1).normal(0.001, 0.02, 1_000_000))
    result = rolling_sharpe(returns, 252)
    check(result.isna().sum() == 251)
