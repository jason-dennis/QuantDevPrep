import pandas as pd
from bars import time_bars
from qdp_test import check_eq, check_frame

COLUMNS = ["open", "high", "low", "close", "volume"]


def at(text):
    return pd.Timestamp(f"2026-03-02 {text}")


def test_example():
    trades = pd.DataFrame({
        "time": [at("09:01:00"), at("09:05:00"), at("09:03:00"), at("09:04:59")],
        "price": [10.0, 10.4, 10.3, 9.9], "size": [100, 50, 200, 100],
    })
    result = time_bars(trades, pd.Timedelta("5min"))
    check_eq(list(result.columns), COLUMNS)
    check_eq(list(result.index), [at("09:00"), at("09:05")])
    check_eq(result.index.name, "start")
    check_eq([list(row) for row in result.to_numpy()], [[10.0, 10.3, 9.9, 9.9, 400], [10.4, 10.4, 10.4, 10.4, 50]])


def test_no_trades():
    trades = pd.DataFrame({"time": pd.to_datetime([]), "price": [], "size": []})
    result = time_bars(trades, pd.Timedelta("5min"))
    check_eq(len(result), 0)
    check_eq(list(result.columns), COLUMNS)
