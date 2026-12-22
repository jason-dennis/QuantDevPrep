import pandas as pd
from factor_report import factor_report
from qdp_test import check_frame

MONDAY, TUESDAY = pd.Timestamp("2026-03-02"), pd.Timestamp("2026-03-03")


def table(*rows):
    return pd.DataFrame(rows, columns=["date", "symbol", "sector", "signal", "next_return"])


DATA = table(
    (TUESDAY, "A", "tech", 1.0, 0.02), (MONDAY, "A", "tech", 4.0, 0.05), (MONDAY, "B", "tech", 2.0, 0.01),
    (MONDAY, "C", "oil", 9.0, 0.02), (MONDAY, "D", "oil", 10.0, -0.01), (TUESDAY, "B", "tech", 1.0, 0.03),
)


def test_example():
    check_frame(factor_report(DATA), pd.DataFrame({"shares": [4, 2], "spread": [0.04, 0.01]}, index=[MONDAY, TUESDAY]))


def test_only_one_share():
    data = table((MONDAY, "A", "tech", 4.0, 0.05))
    check_frame(factor_report(data), pd.DataFrame({"shares": [1], "spread": [0.0]}, index=[MONDAY]))
