import math

import pandas as pd
from book import pressure_report
from qdp_test import check_close, check_eq, check_raises


def prices(*rows):
    table = pd.DataFrame(rows, columns=["time", "middle", "pressure"])
    table["time"] = pd.to_datetime("2026-03-02 " + table["time"])
    return table


TABLE = prices(("09:00:00", 10.0, 0.5), ("09:00:05", 10.1, -0.2), ("09:00:12", 10.3, 0.0), ("09:00:20", 10.2, 0.9))


def test_example():
    result = pressure_report(TABLE, pd.Timedelta("10s"), groups=2)
    check_eq(list(result.columns), ["count", "mean_change", "up", "down"])
    check_eq(list(result.index), [0, 1])
    check_eq(result.index.name, "group")
    check_eq(list(result["count"]), [1, 1])
    check_close(list(result["mean_change"]), [0.2, 0.1])
    check_close(list(result["up"]), [1.0, 1.0])


def test_empty_groups():
    result = pressure_report(TABLE, pd.Timedelta("1h"), groups=3)
    check_eq(list(result["count"]), [0, 0, 0])
    check_close(list(result["mean_change"]), [math.nan] * 3)
    check_raises(ValueError, pressure_report, TABLE, pd.Timedelta("1s"), 0)
