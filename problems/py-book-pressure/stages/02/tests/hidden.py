import numpy as np
import pandas as pd
from book import best_prices
from qdp_test import check_close, check_eq


def random_updates(seed, n, prices):
    rng = np.random.default_rng(seed)
    side = np.where(rng.integers(0, 2, n) == 1, "buy", "sell")
    return pd.DataFrame({
        "time": pd.Timestamp("2026-03-02") + pd.to_timedelta(rng.integers(0, 3, n).cumsum(), unit="s"),
        "side": side, "price": (rng.integers(1, prices, n) + np.where(side == "buy", 0, prices)) / 10,
        "size": rng.integers(0, 4, n) * 10,
    })


def test_compare_with_a_dict():
    for seed in range(15):
        table = random_updates(seed, 120, 9)
        for levels in (1, 3, 50):
            book = {"buy": {}, "sell": {}}
            expected = []
            for row in table.itertuples():
                book[row.side][row.price] = row.size
                bids = sorted(((p, s) for p, s in book["buy"].items() if s), reverse=True)
                asks = sorted((p, s) for p, s in book["sell"].items() if s)
                if not bids or not asks:
                    expected.append([np.nan] * 3)
                    continue
                (bid, b), (ask, a) = bids[0], asks[0]
                buying, selling = sum(s for _, s in bids[:levels]), sum(s for _, s in asks[:levels])
                expected.append([(bid + ask) / 2, (bid * a + ask * b) / (a + b), (buying - selling) / (buying + selling)])
            check_close(best_prices(table, levels)[["middle", "fair", "pressure"]].to_numpy(), expected)


def test_many_updates():
    check_eq(len(best_prices(random_updates(2, 200_000, 1_000), levels=5)), 200_000)
