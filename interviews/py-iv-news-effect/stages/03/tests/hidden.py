import numpy as np
import pandas as pd
from news import average_effect, event_returns
from qdp_test import check, check_close, check_eq


def test_groups_in_another_order():
    windows = pd.DataFrame({-1: [1.0, 2, 3, 4], 0: [0.0, 4, 0, 8]}, index=[10, 11, 12, 13])
    groups = pd.Series(["b", "?", "a", "b", "a"], index=[13, 99, 12, 11, 10])
    result = average_effect(windows, groups)
    check_close(result.loc[-1, "mean"], 2.5)
    check_close(result.loc[-1, "error"], 0.5)
    check_close(result.loc[0, "mean"], 3)
    check_close(result.loc[0, "total"], 5.5)


def test_without_groups_as_before():
    windows = pd.DataFrame({0: [0.01, 0.03]})
    check_close(average_effect(windows).loc[0, "t"], 2)


def test_another_close():
    days = pd.bdate_range("2024-01-01", periods=5)
    prices = pd.DataFrame({"A": [1.0, 2, 4, 5, 8], "B": 1.0}, index=days)
    dates = [pd.Timestamp(t) for t in ("2024-01-02 13:00", "2024-01-02 12:59", "2024-01-02", "2024-01-05 13:00")]
    events = pd.DataFrame({"date": dates, "symbol": "A"})
    result = event_returns(prices, events, 0, 0, close="13:00")
    check_eq(list(result.index), [0, 1, 2])
    check_close(result.loc[0, 0], 0.5)
    check_eq(result.loc[1, 0], result.loc[2, 0])
    check_eq(events["date"].iloc[0], dates[0])


def test_groups_make_us_careful():
    rng = np.random.default_rng(5)
    day = np.repeat(np.arange(12), 40)
    values = rng.normal(0, 0.02, 12)[day] + rng.normal(0, 0.005, 480)
    windows = pd.DataFrame({0: values})
    alone, together = average_effect(windows), average_effect(windows, pd.Series(day))
    check_close(alone.loc[0, "mean"], together.loc[0, "mean"], 1e-9)
    check(together.loc[0, "error"] > 4 * alone.loc[0, "error"])
