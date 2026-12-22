import math

import numpy as np
import pandas as pd
from qdp_test import check, check_close, check_eq
from sharpe import calendar_sharpe, sharpe_ratio, weak_periods


def test_same_as_every_single_window():
    rng = np.random.default_rng(3)
    dates = pd.date_range("2026-01-01", periods=200)[np.sort(rng.choice(200, 90, replace=False))]
    returns = pd.Series(rng.normal(0, 0.01, 90), index=dates)
    returns.iloc[[5, 6, 30, 70]] = math.nan
    returns.iloc[40:50] = -0.002
    for length, least in ((1, 2), (5, 2), (30, 4), (400, 10)):
        result = calendar_sharpe(returns, length, least)
        check(result.index.equals(dates))
        for i, day in enumerate(dates):
            part = returns[(dates > day - pd.Timedelta(days=length)) & (dates <= day)].dropna()
            expected = sharpe_ratio(part) if len(part) >= least else math.nan
            check_close(float(result.iloc[i]), expected, 1e-5 * max(1.0, abs(expected)))


def test_periods_at_both_ends():
    index = pd.bdate_range("2026-03-02", periods=7)
    ratios = pd.Series([0.1, 0.2, 1.0, 0.99, 3, 0.5, 0.5], index=index)
    check_eq(weak_periods(ratios, 1.0), [(index[0], index[1]), (index[3], index[3]), (index[5], index[6])])


def test_no_periods():
    index = pd.bdate_range("2026-03-02", periods=3)
    check_eq(weak_periods(pd.Series([1.0, 2.0, math.nan], index=index), 1.0), [])
    check_eq(weak_periods(pd.Series([math.nan] * 3, index=index), 1.0), [])
