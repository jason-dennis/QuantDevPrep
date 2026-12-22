import math

import numpy as np
import pandas as pd
from qdp_test import check, check_close
from sharpe import rolling_sharpe, sharpe_ratio


def test_same_as_every_single_window():
    dates = pd.bdate_range("2026-01-01", periods=120)
    returns = pd.Series(np.random.default_rng(5).normal(0, 0.01, 120), index=dates)
    returns.iloc[40] = math.nan
    returns.iloc[80:95] = 0.004
    for window in (2, 3, 10, 60):
        result = rolling_sharpe(returns, window)
        check(result.index.equals(dates))
        for i in range(120):
            part = returns.iloc[max(0, i - window + 1):i + 1]
            expected = math.nan if len(part) < window or part.isna().any() else sharpe_ratio(part)
            check_close(float(result.iloc[i]), expected, 1e-5 * max(1.0, abs(expected)))


def test_window_longer_than_the_history():
    check(rolling_sharpe(pd.Series([0.01, 0.02]), 3).isna().all())
