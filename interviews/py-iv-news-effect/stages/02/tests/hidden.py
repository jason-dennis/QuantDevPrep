import math

import numpy as np
import pandas as pd
from news import average_effect, event_returns
from qdp_test import check, check_close, check_eq


def test_by_hand():
    windows = pd.DataFrame([[1.0, 2, 3], [2, 2, 5], [6, 5, 1]], columns=[-1, 0, 1])
    result = average_effect(windows)
    check_close(result.loc[-1, "mean"], 3)
    check_close(result.loc[-1, "error"], math.sqrt(7) / math.sqrt(3))
    check_close(result.loc[0, "t"], 3)
    check_close(result.loc[1, "total"], 9)


def test_find_a_hidden_effect():
    rng = np.random.default_rng(3)
    days = pd.bdate_range("2020-01-01", periods=400)
    returns = rng.normal(0, 0.01, (400, 20))
    events = [(int(rng.integers(5, 390)), int(rng.integers(0, 20))) for _ in range(150)]
    for day, share in events:
        returns[day, share] += 0.02
        returns[day + 1, share] += 0.01
    prices = pd.DataFrame(100 * np.cumprod(1 + returns, axis=0), index=days, columns=[f"S{i}" for i in range(20)])
    table = pd.DataFrame({"date": [days[d] for d, _ in events], "symbol": [f"S{s}" for _, s in events]})
    result = average_effect(event_returns(prices, table, 3, 3))
    check_eq(list(result.index), [-3, -2, -1, 0, 1, 2, 3])
    check(result.loc[0, "t"] > 10)
    check(result.loc[1, "t"] > 5)
    check(abs(result.loc[-2, "t"]) < 4)
    check(0.02 < result.loc[3, "total"] < 0.04)
