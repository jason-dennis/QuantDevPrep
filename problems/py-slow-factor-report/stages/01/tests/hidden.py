import numpy as np
import pandas as pd
from factor_report import factor_report
from qdp_test import check_eq, check_frame


def random_data(rng, days, symbols, sectors, whole_numbers=False):
    dates = pd.bdate_range("2020-01-01", periods=days)
    data = pd.DataFrame({
        "date": np.repeat(dates, symbols),
        "symbol": np.tile([f"S{i:04}" for i in range(symbols)], days),
        "sector": np.tile([f"sector {i % sectors}" for i in range(symbols)], days),
        "signal": rng.integers(0, 4, days * symbols) * 4.0 if whole_numbers else rng.normal(0, 1, days * symbols),
        "next_return": rng.normal(0, 0.01, days * symbols),
    })
    return data.sample(frac=0.8, random_state=1)


def expected_for(data):
    rows = {}
    for date in sorted(set(data["date"])):
        day = data[data["date"] == date]
        average = day.groupby("sector")["signal"].mean().to_dict()
        shares = sorted((r.signal - average[r.sector], r.symbol, r.next_return) for r in day.itertuples())
        k = max(1, len(shares) // 5)
        rows[date] = (len(shares), sum(s[2] for s in shares[-k:]) / k - sum(s[2] for s in shares[:k]) / k)
    return pd.DataFrame(rows.values(), index=list(rows), columns=["shares", "spread"])


def test_random_data():
    data = random_data(np.random.default_rng(1), 6, 23, 4)
    copy = data.copy()
    check_frame(factor_report(data), expected_for(data))
    check_frame(data, copy)


def test_equal_signals():
    # All shares are in sectors of their own or have whole averages, so equal values are exactly equal.
    data = random_data(np.random.default_rng(2), 5, 24, 24, whole_numbers=True)
    check_frame(factor_report(data), expected_for(data))


def test_complete_history():
    data = random_data(np.random.default_rng(3), 1_250, 500, 11)
    result = factor_report(data)
    check_eq((len(result), int(result["shares"].sum())), (1_250, 500_000))
