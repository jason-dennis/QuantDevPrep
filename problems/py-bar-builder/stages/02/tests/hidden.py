import numpy as np
import pandas as pd
from bars import time_bars
from qdp_test import check, check_eq


def at(text, day=2):
    return pd.Timestamp(f"2026-03-{day:02} {text}")


def table(*rows):
    return pd.DataFrame(rows, columns=["time", "price", "size"])


def test_borders_of_the_day():
    trades = table((at("09:29:59"), 1.0, 1), (at("09:30"), 2.0, 1), (at("15:59:59"), 3.0, 1), (at("16:00"), 4.0, 1))
    result = time_bars(trades, pd.Timedelta("90min"), "09:30", "16:00")
    check_eq(list(result.index), [at("09:30"), at("15:30")])
    check_eq(list(result["close"]), [2.0, 3.0])


def test_normal_day_as_before():
    trades = table((at("00:00"), 1.0, 1), (at("23:59:59"), 2.0, 2))
    result = time_bars(trades, pd.Timedelta("6h"), fill=True)
    check_eq(list(result["volume"]), [1, 0, 0, 2])
    check_eq(list(result["high"]), [1.0, 1.0, 1.0, 2.0])
    check_eq(list(time_bars(trades, pd.Timedelta("6h")).index), [at("00:00"), at("18:00")])


def test_quiet_bars_use_the_close():
    trades = table((at("09:00"), 5.0, 1), (at("09:01"), 9.0, 1), (at("09:02"), 3.0, 1), (at("09:03"), 6.0, 1),
                   (at("09:25"), 7.0, 1))
    result = time_bars(trades, pd.Timedelta("10min"), "09:00", "10:00", fill=True)
    check_eq([list(row) for row in result.iloc[:3].to_numpy()], [[5.0, 9.0, 3.0, 6.0, 4], [6.0] * 4 + [0], [7.0] * 4 + [1]])


def test_days_without_trades_in_the_trading_hours():
    trades = table((at("10:00", 2), 1.0, 1), (at("22:00", 3), 9.0, 1), (at("10:30", 9), 2.0, 1))
    result = time_bars(trades, pd.Timedelta("1h"), "09:00", "12:00", fill=True)
    check_eq(list(result.index), [at("10:00", 2), at("11:00", 2), at("09:00", 9), at("10:00", 9), at("11:00", 9)])
    check_eq(list(result["open"]), [1.0, 1.0, 1.0, 2.0, 2.0])
    check(np.issubdtype(result["volume"].dtype, np.integer))


def test_nothing_in_the_trading_hours():
    trades = table((at("20:00"), 1.0, 1))
    for fill in (True, False):
        result = time_bars(trades, pd.Timedelta("1h"), "09:00", "12:00", fill=fill)
        check_eq(len(result), 0)
        check_eq(list(result.columns), ["open", "high", "low", "close", "volume"])


def test_strange_length():
    trades = table((at("09:00"), 1.0, 1), (at("09:21"), 2.0, 1))
    result = time_bars(trades, pd.Timedelta("7min"), "09:00", "09:30", fill=True)
    check_eq(list(result.index), [at("09:00"), at("09:07"), at("09:14"), at("09:21"), at("09:28")])
