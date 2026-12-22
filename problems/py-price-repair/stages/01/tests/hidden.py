import math

import numpy as np
import pandas as pd
from price_table import to_table
from qdp_test import check_eq, check_frame

NAN = math.nan


def day(number):
    return pd.Timestamp(2026, 3, number)


def rows_table(*rows):
    return pd.DataFrame([(day(d), s, c) for d, s, c in rows], columns=["date", "symbol", "close"])


def test_last_row_counts_even_if_it_is_bad():
    table = to_table(rows_table((2, "A", 5.0), (2, "A", -1.0), (3, "A", NAN), (3, "A", 6.0)))
    check_frame(table, pd.DataFrame({"A": [NAN, 6.0]}, index=[day(2), day(3)]))


def test_symbol_without_any_price():
    table = to_table(rows_table((2, "B", 1.0), (3, "A", 0.0)))
    check_frame(table, pd.DataFrame({"A": [NAN, NAN], "B": [1.0, NAN]}, index=[day(2), day(3)]))


def test_symbol_only_on_a_weekend():
    table = to_table(rows_table((2, "B", 1.0), (8, "A", 3.0)))
    check_frame(table, pd.DataFrame({"B": [1.0]}, index=[day(2)]))


def test_missing_weeks():
    table = to_table(rows_table((2, "A", 1.0), (20, "A", 2.0)))
    check_eq(len(table), 15)
    check_eq(int(table["A"].notna().sum()), 2)


def test_input_is_not_changed_and_can_be_empty():
    rows = rows_table((3, "A", 0.0), (2, "A", 1.0), (2, "A", 2.0))
    copy = rows.copy()
    to_table(rows)
    check_frame(rows, copy)
    check_eq(to_table(rows.iloc[:0]).shape, (0, 0))


def test_compare_with_a_loop():
    rng = np.random.default_rng(1)
    rows = rows_table(*((int(d), s, float(c)) for d, s, c in
                        zip(rng.integers(1, 32, 400), rng.choice(list("ABCDEFGH"), 400), rng.integers(-1, 30, 400))))
    values = {}
    for row in rows.itertuples():
        if row.date.dayofweek < 5:
            values[row.date, row.symbol] = row.close if row.close > 0 else NAN
    days = pd.bdate_range(min(d for d, _ in values), max(d for d, _ in values))
    symbols = sorted({s for _, s in values})
    expected = pd.DataFrame({s: [values.get((d, s), NAN) for d in days] for s in symbols}, index=days)
    check_frame(to_table(rows), expected)
