import numpy as np
import pandas as pd
from bars import volume_bars
from qdp_test import check, check_eq


def random_trades(seed, n, largest):
    rng = np.random.default_rng(seed)
    return pd.DataFrame({
        "time": pd.Timestamp("2026-03-02") + pd.to_timedelta(rng.integers(0, 40, n), unit="s"),
        "price": rng.integers(90, 110, n) / 10, "size": rng.integers(1, largest, n),
    })


def test_compare_with_single_pieces():
    for seed in range(40):
        trades = random_trades(seed, 25, 12)
        pieces = 1 + seed % 17
        single = [(t.time, t.price) for t in trades.sort_values("time", kind="stable").itertuples() for _ in range(t.size)]
        expected = []
        for i in range(0, len(single) - pieces + 1, pieces):
            part = single[i:i + pieces]
            prices = [p for _, p in part]
            expected.append([part[0][0], part[-1][0], prices[0], max(prices), min(prices), prices[-1], pieces])
        result = volume_bars(trades, pieces)
        check_eq([list(row) for row in result.itertuples(index=False)], expected)
        check_eq(list(result.index), list(range(len(expected))))


def test_very_large_trades():
    trades = pd.DataFrame({
        "time": pd.to_datetime(["2026-03-02 09:00", "2026-03-02 09:01"]), "price": [5.0, 6.0],
        "size": [3_000_000_000, 3_000_000_000],
    })
    result = volume_bars(trades, 2_000_000_000)
    check_eq(list(result["open"]), [5.0, 5.0, 6.0])
    check_eq(list(result["close"]), [5.0, 6.0, 6.0])


def test_many_trades():
    trades = random_trades(3, 1_000_000, 100)
    result = volume_bars(trades, 500)
    check_eq(len(result), int(trades["size"].sum()) // 500)
    check((result["low"] <= result["high"]).all())
