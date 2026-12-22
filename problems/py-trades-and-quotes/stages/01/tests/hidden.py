import numpy as np
import pandas as pd
from execution import add_quotes
from qdp_test import check, check_eq, check_frame

START = pd.Timestamp("2026-03-02 09:00")


def random_tables(rng, trades, quotes, seconds, symbols):
    names = np.array(symbols)
    t = pd.DataFrame({
        "time": START + pd.to_timedelta(rng.integers(0, seconds, trades), unit="s"),
        "symbol": names[rng.integers(0, len(names), trades)],
        "price": rng.uniform(9, 11, trades), "size": rng.integers(1, 500, trades),
    }, index=rng.permutation(trades) + 1000)
    q = pd.DataFrame({
        "time": START + pd.to_timedelta(rng.integers(0, seconds, quotes), unit="s"),
        "symbol": names[rng.integers(0, len(names), quotes)],
        "bid": rng.uniform(8, 9, quotes),
    })
    return t, q.assign(ask=q["bid"] + 1)


def test_compare_with_a_simple_search():
    rng = np.random.default_rng(2)
    for _ in range(25):
        trades, quotes = random_tables(rng, 15, 30, 20, ["A", "B", "C"])
        before = quotes.copy()
        bids, asks = [], []
        for trade in trades.itertuples():
            fits = quotes[(quotes["symbol"] == trade.symbol) & (quotes["time"] <= trade.time)]
            fits = fits[fits["time"] == fits["time"].max()]
            bids.append(fits["bid"].iloc[-1] if len(fits) else np.nan)
            asks.append(fits["ask"].iloc[-1] if len(fits) else np.nan)
        check_frame(add_quotes(trades, quotes), trades.assign(bid=bids, ask=asks))
        check_frame(quotes, before)


def test_the_same_index_several_times():
    trades, quotes = random_tables(np.random.default_rng(1), 6, 50, 20, ["A"])
    trades.index = [7, 7, 1, 1, 0, 7]
    result = add_quotes(trades, quotes)
    check_eq(list(result.index), [7, 7, 1, 1, 0, 7])
    check_eq(list(result["price"]), list(trades["price"]))


def test_empty_tables():
    trades, quotes = random_tables(np.random.default_rng(1), 5, 5, 20, ["A"])
    check(add_quotes(trades, quotes.iloc[:0])["bid"].isna().all())
    check_eq(len(add_quotes(trades.iloc[:0], quotes)), 0)


def test_many_rows():
    trades, quotes = random_tables(np.random.default_rng(3), 200_000, 1_000_000, 20_000, list("ABCDEFGH"))
    result = add_quotes(trades, quotes)
    check(result["bid"].notna().mean() > 0.99)
