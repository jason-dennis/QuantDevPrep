import numpy as np
import pandas as pd
from bars import time_bars
from qdp_test import check, check_eq


def random_trades(seed, n, seconds):
    rng = np.random.default_rng(seed)
    return pd.DataFrame({
        "symbol": "X", "time": pd.Timestamp("2026-03-02") + pd.to_timedelta(rng.integers(0, seconds, n), unit="s"),
        "size": rng.integers(1, 100, n), "price": rng.integers(90, 110, n) / 10,
    }, index=rng.integers(0, 5, n))


def test_compare_with_a_loop():
    for seed in range(15):
        trades = random_trades(seed, 80, 300_000)
        before = trades.copy()
        for hours in (1, 6, 24):
            expected = {}
            rows = sorted(trades.itertuples(index=False), key=lambda t: t.time)
            for t in rows:
                key = pd.Timestamp(t.time.year, t.time.month, t.time.day) + pd.Timedelta(hours=t.time.hour // hours * hours)
                expected.setdefault(key, []).append(t)
            result = time_bars(trades, pd.Timedelta(hours=hours))
            check_eq(list(result.index), sorted(expected))
            for bar in result.itertuples():
                group = expected[bar.Index]
                prices = [t.price for t in group]
                check_eq((bar.open, bar.high, bar.low, bar.close, bar.volume),
                         (prices[0], max(prices), min(prices), prices[-1], sum(t.size for t in group)))
        check(trades.equals(before))


def test_many_trades_at_the_same_time():
    trades = random_trades(3, 200, 4)
    first = trades[trades["time"] == trades["time"].min()]["price"].iloc[0]
    last = trades[trades["time"] == trades["time"].max()]["price"].iloc[-1]
    bar = time_bars(trades, pd.Timedelta("1min")).iloc[0]
    check_eq([float(bar["open"]), float(bar["close"])], [float(first), float(last)])


def test_many_trades():
    result = time_bars(random_trades(1, 1_000_000, 86_400), pd.Timedelta("1min"))
    check_eq(len(result), 1440)
