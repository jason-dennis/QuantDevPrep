import math

import pandas as pd
from book import best_prices
from qdp_test import check_close, check_eq, check_raises


def updates(*rows, start="2026-03-02 09:00"):
    table = pd.DataFrame(rows, columns=["side", "price", "size"])
    table.insert(0, "time", pd.date_range(start, periods=len(rows), freq="1s"))
    return table


def test_example():
    table = updates(("buy", 10.0, 900), ("buy", 9.9, 100), ("sell", 10.2, 100), ("sell", 10.3, 500))
    names = ["middle", "fair", "pressure"]
    check_eq(list(best_prices(table).columns)[5:], names)
    check_close(list(best_prices(table)[names].iloc[-1]), [10.1, 10.18, 0.8])
    check_close(list(best_prices(table, levels=2)[names].iloc[-1]), [10.1, 10.18, 0.25])
    check_close(list(best_prices(table)[names].iloc[1]), [math.nan] * 3)


def test_wrong_levels():
    check_raises(ValueError, best_prices, updates(("buy", 1.0, 1)), 0)
