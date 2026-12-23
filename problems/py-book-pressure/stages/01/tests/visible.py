import math

import pandas as pd
from book import best_prices
from qdp_test import check_close, check_eq


def updates(*rows, start="2026-03-02 09:00"):
    table = pd.DataFrame(rows, columns=["side", "price", "size"])
    table.insert(0, "time", pd.date_range(start, periods=len(rows), freq="1s"))
    return table


def test_example():
    table = updates(("buy", 10.0, 500), ("sell", 10.2, 100), ("buy", 10.1, 50), ("buy", 10.1, 0), ("sell", 10.2, 300))
    result = best_prices(table)
    check_eq(list(result.columns)[:5], ["time", "bid", "bid_size", "ask", "ask_size"])
    check_close(list(result["bid"]), [10.0, 10.0, 10.1, 10.0, 10.0])
    check_eq(list(result["bid_size"]), [500, 500, 50, 500, 500])
    check_close(list(result["ask"]), [math.nan, 10.2, 10.2, 10.2, 10.2])
    check_eq(list(result["ask_size"]), [0, 100, 100, 100, 300])
    check_eq(list(result["time"]), list(table["time"]))


def test_remove_what_is_not_there():
    result = best_prices(updates(("sell", 5.0, 0), ("sell", 5.0, 1), ("sell", 4.0, 0), ("sell", 5.0, 0)))
    check_close(list(result["ask"]), [math.nan, 5.0, 5.0, math.nan])
