import math

import pandas as pd
from price_table import to_table
from qdp_test import check_eq, check_frame

NAN = math.nan


def day(number):
    return pd.Timestamp(2026, 3, number)


def rows_table(*rows):
    return pd.DataFrame([(day(d), s, c) for d, s, c in rows], columns=["date", "symbol", "close"])


def test_example():
    rows = rows_table((9, "XYZ", 50.0), (6, "ABC", 10.0), (6, "ABC", 10.5), (7, "ABC", 99.0), (10, "XYZ", 0.0))
    expected = pd.DataFrame({"ABC": [10.5, NAN, NAN], "XYZ": [NAN, 50.0, NAN]}, index=[day(6), day(9), day(10)])
    check_frame(to_table(rows), expected)


def test_only_weekend():
    check_eq(to_table(rows_table((7, "ABC", 10.0), (8, "ABC", 10.0))).shape, (0, 0))
