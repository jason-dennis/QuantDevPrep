import math

import numpy as np
import pandas as pd
from execution import add_quotes
from qdp_test import check_close, check_frame

START = pd.Timestamp("2026-03-02 09:00")


def at(second):
    return START + pd.Timedelta(seconds=second)


def test_all_kinds_of_broken_quotes():
    trades = pd.DataFrame({"time": [at(9)], "symbol": "A", "price": [1.0], "size": [1]})
    for bid, ask in ((math.nan, 2.0), (1.0, math.nan), (0.0, 1.0), (-1.0, 1.0), (2.0, 1.9)):
        quotes = pd.DataFrame({"time": [at(1), at(2)], "symbol": "A", "bid": [5.0, bid], "ask": [5.5, ask]})
        check_close(add_quotes(trades, quotes)["bid"], [5.0])
        check_close(add_quotes(trades, quotes.iloc[1:])["bid"], [math.nan])
    equal = pd.DataFrame({"time": [at(1)], "symbol": "A", "bid": [5.0], "ask": [5.0]})
    check_close(add_quotes(trades, equal)["ask"], [5.0])


def test_compare_with_a_simple_search():
    rng = np.random.default_rng(6)
    for _ in range(25):
        quotes = pd.DataFrame({
            "time": START + pd.to_timedelta(rng.integers(0, 30, 40), unit="s"),
            "symbol": rng.choice(["A", "B"], 40),
            "bid": rng.choice([0.0, 1.0, 2.0, 3.0, math.nan], 40), "ask": rng.choice([1.0, 2.0, 3.0, 4.0], 40),
        })
        trades = pd.DataFrame({
            "time": START + pd.to_timedelta(rng.integers(0, 30, 12), unit="s"),
            "symbol": rng.choice(["A", "B"], 12), "price": 1.0, "size": 1,
        })
        age = pd.Timedelta(seconds=int(rng.integers(0, 8)))
        bids, asks = [], []
        for trade in trades.itertuples():
            fits = [q for q in quotes.itertuples()
                    if q.symbol == trade.symbol and trade.time - age <= q.time <= trade.time and 0 < q.bid <= q.ask]
            latest = max((q.time for q in fits), default=None)
            best = [q for q in fits if q.time == latest]
            bids.append(best[-1].bid if best else math.nan)
            asks.append(best[-1].ask if best else math.nan)
        check_frame(add_quotes(trades, quotes, age), trades.assign(bid=bids, ask=asks))
