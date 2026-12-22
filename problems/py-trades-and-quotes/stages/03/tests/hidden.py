import numpy as np
import pandas as pd
from execution import execution_costs
from qdp_test import check, check_frame

START = pd.Timestamp("2026-03-02 09:00")


def tables(rng, trades, quotes, seconds):
    names = np.array(list("ABCDE"))
    q = pd.DataFrame({
        "time": START + pd.to_timedelta(rng.integers(0, seconds, quotes), unit="s"),
        "symbol": names[rng.integers(0, 5, quotes)], "bid": rng.integers(-1, 20, quotes) / 2,
    })
    q["ask"] = q["bid"] + rng.integers(-1, 4, quotes) / 2
    t = pd.DataFrame({
        "time": START + pd.to_timedelta(rng.integers(0, seconds, trades), unit="s"),
        "symbol": names[rng.integers(0, 5, trades)], "price": rng.integers(1, 40, trades) / 4,
        "size": rng.integers(1, 50, trades),
    })
    return t, q


def test_compare_with_a_loop():
    rng = np.random.default_rng(4)
    for _ in range(20):
        trades, quotes = tables(rng, 40, 40, 60)
        age = pd.Timedelta(seconds=15)
        rows = {}
        for trade in trades.itertuples():
            fits = [q for q in quotes.itertuples()
                    if q.symbol == trade.symbol and trade.time - age <= q.time <= trade.time and 0 < q.bid <= q.ask]
            if not fits:
                continue
            latest = max(q.time for q in fits)
            quote = [q for q in fits if q.time == latest][-1]
            middle = (quote.bid + quote.ask) / 2
            row = rows.setdefault(trade.symbol, [0, 0, 0, 0.0, 0])
            row[0] += 1
            row[1] += trade.price > middle
            row[2] += trade.price < middle
            row[3] += abs(trade.price - middle) / middle * 10_000 * trade.size
            row[4] += trade.size
        expected = pd.DataFrame([[n, b, s, c / v] for _, (n, b, s, c, v) in sorted(rows.items())], index=sorted(rows),
                                columns=["trades", "buys", "sells", "cost_bps"])
        check_frame(execution_costs(trades, quotes, age), expected, 1e-7)


def test_many_rows():
    trades, quotes = tables(np.random.default_rng(3), 200_000, 1_000_000, 20_000)
    check(execution_costs(trades, quotes)["trades"].sum() > 190_000)
