import math

import pandas as pd
from factor_report import information_coefficient
from qdp_test import check_close


def one_day(signals, returns, day=2):
    return pd.DataFrame({
        "date": pd.Timestamp(2026, 3, day), "symbol": list("ABCDEFGH")[:len(signals)], "sector": "all",
        "signal": signals, "next_return": returns,
    })


def test_example():
    check_close(information_coefficient(one_day([1.0, 2, 3, 3], [0.01, 0.03, 0.02, 0.05])), [0.6324555320336759])


def test_perfect_and_no_connection():
    data = pd.concat([one_day([1.0, 2, 4], [1.0, 5, 6], 4), one_day([1.0, 2, 4], [0.3, 0.2, 0.1], 3),
                      one_day([1.0, 1, 1], [1.0, 5, 6], 5), one_day([1.0], [1.0], 6)])
    check_close(information_coefficient(data), [-1.0, 1.0, math.nan, math.nan])
