import pandas as pd
from bars import volume_bars
from qdp_test import check_eq


def at(text):
    return pd.Timestamp(f"2026-03-02 {text}")


def test_example():
    trades = pd.DataFrame({
        "time": [at("09:00"), at("09:01"), at("09:07"), at("09:08")],
        "price": [10.0, 10.5, 10.2, 9.0], "size": [60, 30, 130, 50],
    })
    result = volume_bars(trades, 100)
    check_eq(list(result.columns), ["start", "end", "open", "high", "low", "close", "volume"])
    check_eq(list(result["start"]), [at("09:00"), at("09:07")])
    check_eq(list(result["end"]), [at("09:07"), at("09:07")])
    check_eq([list(row) for row in result[["open", "high", "low", "close", "volume"]].to_numpy()],
             [[10.0, 10.5, 10.0, 10.2, 100], [10.2, 10.2, 10.2, 10.2, 100]])


def test_not_enough():
    trades = pd.DataFrame({"time": [at("09:00")], "price": [1.0], "size": [99]})
    check_eq(len(volume_bars(trades, 100)), 0)
    check_eq(len(volume_bars(trades.iloc[:0], 100)), 0)
    check_eq(len(volume_bars(trades, 99)), 1)
