import pandas as pd
from execution import execution_costs
from qdp_test import check_eq, check_frame


def at(second):
    return pd.Timestamp("2026-03-02 09:00") + pd.Timedelta(seconds=second)


QUOTES = pd.DataFrame({"time": [at(0), at(0)], "symbol": ["XYZ", "ABC"], "bid": [9.0, 99.0], "ask": [11.0, 101.0]})
COLUMNS = ["trades", "buys", "sells", "cost_bps"]


def test_example():
    trades = pd.DataFrame({"time": [at(1), at(2)], "symbol": "ABC", "price": [101.0, 99.5], "size": [100, 300]})
    check_frame(execution_costs(trades, QUOTES), pd.DataFrame([[2, 1, 1, 62.5]], index=["ABC"], columns=COLUMNS))


def test_two_symbols():
    trades = pd.DataFrame({
        "time": [at(1), at(2), at(3), at(4)], "symbol": ["XYZ", "ABC", "XYZ", "???"],
        "price": [10.0, 100.0, 10.5, 1.0], "size": [1, 7, 3, 5],
    })
    expected = pd.DataFrame([[1, 0, 0, 0.0], [2, 1, 0, 375.0]], index=["ABC", "XYZ"], columns=COLUMNS)
    check_frame(execution_costs(trades, QUOTES), expected)


def test_nothing_left():
    trades = pd.DataFrame({"time": [at(9)], "symbol": "ABC", "price": [101.0], "size": [100]})
    result = execution_costs(trades, QUOTES, pd.Timedelta(seconds=8))
    check_eq((len(result), list(result.columns)), (0, COLUMNS))
