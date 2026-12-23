import numpy as np
import pandas as pd
from book import best_prices
from qdp_test import check_close, check_eq


def random_updates(seed, n, prices):
    rng = np.random.default_rng(seed)
    return pd.DataFrame({
        "time": pd.Timestamp("2026-03-02") + pd.to_timedelta(rng.integers(0, 3, n).cumsum(), unit="s"),
        "side": np.where(rng.integers(0, 2, n) == 1, "buy", "sell"),
        "price": rng.integers(1, prices, n) / 10, "size": rng.integers(0, 4, n) * 10,
    }, index=np.arange(n) * 3 + 7)


def test_compare_with_a_dict():
    for seed in range(20):
        table = random_updates(seed, 150, 12)
        book = {"buy": {}, "sell": {}}
        expected = []
        for row in table.itertuples():
            book[row.side][row.price] = row.size
            bids = {p: s for p, s in book["buy"].items() if s}
            asks = {p: s for p, s in book["sell"].items() if s}
            bid, ask = max(bids, default=np.nan), min(asks, default=np.nan)
            expected.append([bid, bids.get(bid, 0), ask, asks.get(ask, 0)])
        result = best_prices(table)
        check_eq(list(result.index), list(table.index))
        check_close(result[["bid", "bid_size", "ask", "ask_size"]].to_numpy(dtype=float), expected)


def test_no_updates():
    result = best_prices(random_updates(1, 0, 5))
    check_eq(len(result), 0)
    check_eq(list(result.columns)[:5], ["time", "bid", "bid_size", "ask", "ask_size"])


def test_many_updates():
    check_eq(len(best_prices(random_updates(2, 200_000, 2_000))), 200_000)
