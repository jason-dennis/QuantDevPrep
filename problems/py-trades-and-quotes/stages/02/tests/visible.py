import math

import pandas as pd
from execution import add_quotes
from qdp_test import check_frame

NAN = math.nan


def at(second):
    return pd.Timestamp("2026-03-02 09:00") + pd.Timedelta(seconds=second)


def test_example():
    quotes = pd.DataFrame({"time": [at(0), at(5)], "symbol": "ABC", "bid": [10.0, 0.0], "ask": [10.2, 10.2]})
    trades = pd.DataFrame({"time": [at(7)], "symbol": "ABC", "price": [10.2], "size": [100]})
    good = trades.assign(bid=[10.0], ask=[10.2])
    check_frame(add_quotes(trades, quotes), good)
    check_frame(add_quotes(trades, quotes, pd.Timedelta(seconds=7)), good)
    check_frame(add_quotes(trades, quotes, pd.Timedelta(seconds=6)), trades.assign(bid=[NAN], ask=[NAN]))
