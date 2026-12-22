import math

import pandas as pd
from execution import add_quotes
from qdp_test import check_eq, check_frame

NAN = math.nan


def at(text):
    return pd.Timestamp(f"2026-03-02 {text}")


def trades_table(*rows):
    return pd.DataFrame(rows, columns=["time", "symbol", "price", "size"])


def quotes_table(*rows):
    return pd.DataFrame(rows, columns=["time", "symbol", "bid", "ask"])


QUOTES = quotes_table((at("09:00:00"), "ABC", 10.0, 10.2), (at("09:00:10"), "ABC", 10.1, 10.3))


def test_example():
    trades = trades_table((at("09:00:05"), "ABC", 10.2, 100), (at("09:00:10"), "ABC", 10.1, 200),
                          (at("08:59:59"), "ABC", 10.0, 50))
    check_frame(add_quotes(trades, QUOTES), trades.assign(bid=[10.0, 10.1, NAN], ask=[10.2, 10.3, NAN]))
    check_eq(list(trades.columns), ["time", "symbol", "price", "size"])


def test_other_symbols():
    trades = trades_table((at("09:00:05"), "DEF", 10.2, 100))
    check_frame(add_quotes(trades, QUOTES), trades.assign(bid=[NAN], ask=[NAN]))
