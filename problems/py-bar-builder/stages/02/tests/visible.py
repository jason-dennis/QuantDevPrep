import pandas as pd
from bars import time_bars
from qdp_test import check_eq


def at(text, day=2):
    return pd.Timestamp(f"2026-03-{day:02} {text}")


def table(*rows):
    return pd.DataFrame(rows, columns=["time", "price", "size"])


def test_example():
    trades = table((at("09:40"), 10.0, 100), (at("20:00"), 99.0, 100), (at("11:35"), 11.0, 100))
    result = time_bars(trades, pd.Timedelta("60min"), "09:30", "13:00", fill=True)
    check_eq(list(result.index), [at("09:30"), at("10:30"), at("11:30"), at("12:30")])
    check_eq(list(result["open"]), [10.0, 10.0, 11.0, 11.0])
    check_eq(list(result["low"]), [10.0, 10.0, 11.0, 11.0])
    check_eq(list(result["volume"]), [100, 0, 100, 0])
    check_eq(len(time_bars(trades, pd.Timedelta("60min"), "09:30", "13:00")), 2)


def test_the_next_day():
    trades = table((at("12:00"), 10.0, 5), (at("10:00", 4), 12.0, 5))
    result = time_bars(trades, pd.Timedelta("2h"), "09:00", "13:00", fill=True)
    # On the first day, the bar of 09:00 comes before the first trade.
    check_eq(list(result.index), [at("11:00"), at("09:00", 4), at("11:00", 4)])
    check_eq(list(result["close"]), [10.0, 12.0, 12.0])
