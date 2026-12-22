import math

import pandas as pd
from qdp_test import check_close, check_eq, check_raises
from sharpe import calendar_sharpe, weak_periods

NAN = math.nan


def days(*numbers):
    return pd.DatetimeIndex([pd.Timestamp(2026, 3, n) for n in numbers])


def test_example():
    returns = pd.Series([0.01, 0.03, 0.02], index=days(2, 3, 9))
    check_close(calendar_sharpe(returns, 7, 2), [NAN, 22.449944, 56.124861], 1e-5)
    check_close(calendar_sharpe(returns, 6, 2), [NAN, 22.449944, NAN], 1e-5)


def test_weak_periods():
    ratios = pd.Series([1.0, -0.5, NAN, -0.1, 2.0], index=days(2, 3, 4, 5, 6))
    check_eq(weak_periods(ratios, 0), [(pd.Timestamp(2026, 3, 3), pd.Timestamp(2026, 3, 5))])


def test_bad_parameters():
    returns = pd.Series([0.01, 0.03], index=days(2, 3))
    check_raises(ValueError, calendar_sharpe, returns, 0, 2)
    check_raises(ValueError, calendar_sharpe, returns, 7, 1)
