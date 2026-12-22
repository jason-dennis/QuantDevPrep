import math

import numpy as np
import pandas as pd
from factor_report import information_coefficient
from qdp_test import check, check_close, check_eq


def random_data(rng, days, symbols):
    dates = pd.bdate_range("2020-01-01", periods=days)
    signal = rng.normal(0, 1, days * symbols)
    data = pd.DataFrame({
        "date": np.repeat(dates, symbols), "symbol": np.tile([f"S{i:04}" for i in range(symbols)], days),
        "sector": np.tile([f"sector {i % 5}" for i in range(symbols)], days), "signal": signal,
        "next_return": (signal * 0.2 + rng.normal(0, 1, days * symbols)).round(1),
    })
    return data.sample(frac=0.8, random_state=1)


def ranks(values):
    return [1 + sum(o < v for o in values) + (sum(o == v for o in values) - 1) / 2 for v in values]


def test_compare_with_a_loop():
    data = random_data(np.random.default_rng(4), 12, 31)
    expected = []
    for date in sorted(set(data["date"])):
        day = data[data["date"] == date]
        average = day.groupby("sector")["signal"].mean().to_dict()
        x = ranks([r.signal - average[r.sector] for r in day.itertuples()])
        y = ranks(day["next_return"].tolist())
        expected.append(float(np.corrcoef(x, y)[0, 1]))
    check_close(information_coefficient(data), expected)


def test_complete_history():
    result = information_coefficient(random_data(np.random.default_rng(3), 1_250, 500))
    check_eq(len(result), 1_250)
    check(0.1 < result.mean() < 0.3 and not math.isnan(result.min()))
