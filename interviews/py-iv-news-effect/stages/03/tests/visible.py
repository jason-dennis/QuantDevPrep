import pandas as pd
from news import average_effect, event_returns
from qdp_test import check_close, check_eq


def test_after_the_close():
    days = pd.bdate_range("2024-01-01", periods=8)
    prices = pd.DataFrame({"A": [1.0, 2, 3, 4, 5, 6, 7, 8], "B": 1.0}, index=days)
    dates = pd.to_datetime(["2024-01-03 15:59", "2024-01-03 16:00", "2024-01-05 18:00"])
    result = event_returns(prices, pd.DataFrame({"date": dates, "symbol": "A"}), 0, 0)
    for label, value in enumerate([1 / 2, 1 / 3, 1 / 5]):
        check_close(result.loc[label, 0], value / 2)


def test_groups():
    windows = pd.DataFrame({0: [1.0, 3.0, 4.0]}, index=["a", "b", "c"])
    result = average_effect(windows, pd.Series(["x", "x", "y"], index=["a", "b", "c"]))
    check_close(result.loc[0, "mean"], 3)
    check_close(result.loc[0, "error"], 1)
