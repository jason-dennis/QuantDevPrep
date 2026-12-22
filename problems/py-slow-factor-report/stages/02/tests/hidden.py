import math

import numpy as np
import pandas as pd
from factor_report import turnover
from qdp_test import check, check_close, check_eq


def random_data(rng, days, symbols):
    dates = pd.bdate_range("2020-01-01", periods=days)
    data = pd.DataFrame({
        "date": np.repeat(dates, symbols), "symbol": np.tile([f"S{i:04}" for i in range(symbols)], days),
        "sector": np.tile([f"sector {i % 5}" for i in range(symbols)], days),
        "signal": rng.normal(0, 1, days * symbols) + np.tile(np.arange(symbols) % 7, days),
        "next_return": 0.0,
    })
    return data.sample(frac=0.8, random_state=1)


def test_compare_with_a_loop():
    data = random_data(np.random.default_rng(4), 40, 31)
    before, expected = None, []
    for date in sorted(set(data["date"])):
        day = data[data["date"] == date]
        average = day.groupby("sector")["signal"].mean().to_dict()
        shares = sorted((r.signal - average[r.sector], r.symbol) for r in day.itertuples())
        best = {symbol for _, symbol in shares[-max(1, len(shares) // 5):]}
        expected.append(math.nan if before is None else len(best - before) / len(best))
        before = best
    check_close(turnover(data), expected)


def test_only_one_day():
    data = random_data(np.random.default_rng(4), 1, 31)
    check_close(turnover(data), [math.nan])


def test_complete_history():
    result = turnover(random_data(np.random.default_rng(3), 1_250, 500))
    check_eq(len(result), 1_250)
    check(0 < result.mean() < 1)
