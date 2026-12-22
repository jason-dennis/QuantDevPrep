import math

import pandas as pd
from price_table import find_spikes, remove_spikes
from qdp_test import check_close, check_eq

NAN = math.nan


def column(*prices):
    return pd.DataFrame({"A": prices}, index=pd.bdate_range("2026-03-02", periods=len(prices)), dtype=float)


def test_example():
    table = column(100, 105, 1050, 104, 60, 61)
    check_eq(find_spikes(table, 0.5)["A"].tolist(), [False, False, True, False, False, False])
    cleaned, count = remove_spikes(table, 0.5)
    check_close(cleaned["A"], [100, 105, NAN, 104, 60, 61])
    check_eq(count, 1)
    check_close(table["A"], [100, 105, 1050, 104, 60, 61])


def test_missing_days_are_skipped():
    check_eq(find_spikes(column(100, NAN, 10, NAN, NAN, 101), 0.5)["A"].tolist(), [False, False, True, False, False, False])
