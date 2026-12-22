import numpy as np
import pandas as pd


def _valid(quotes: pd.DataFrame) -> pd.DataFrame:
    # A comparison with NaN is always false.
    return quotes[(quotes["bid"] > 0) & (quotes["bid"] <= quotes["ask"])]


def add_quotes(
    trades: pd.DataFrame, quotes: pd.DataFrame, max_age: pd.Timedelta | None = None,
) -> pd.DataFrame:
    """The trades with two more columns: bid and ask at the time of the trade."""
    quotes = _valid(quotes)
    # Stable, so that of several quotes at the same time the last one stays last.
    right = quotes[["time", "symbol", "bid", "ask"]].sort_values("time", kind="stable")
    left = trades[["time", "symbol"]].assign(row=range(len(trades))).sort_values("time", kind="stable")
    joined = pd.merge_asof(left, right, on="time", by="symbol", tolerance=max_age)
    joined = joined.sort_values("row")
    return trades.assign(bid=joined["bid"].to_numpy(), ask=joined["ask"].to_numpy())


def execution_costs(
    trades: pd.DataFrame, quotes: pd.DataFrame, max_age: pd.Timedelta | None = None,
) -> pd.DataFrame:
    """One row for every symbol: number of trades, buys, sells and the average cost."""
    table = add_quotes(trades, quotes, max_age).dropna(subset=["bid", "ask"])
    middle = (table["bid"] + table["ask"]) / 2
    side = np.sign(table["price"] - middle)
    table = table.assign(
        buy=(side > 0).astype(int),
        sell=(side < 0).astype(int),
        weighted=(table["price"] - middle).abs() / middle * 10_000 * table["size"],
    )
    groups = table.groupby("symbol")
    return pd.DataFrame({
        "trades": groups.size(),
        "buys": groups["buy"].sum(),
        "sells": groups["sell"].sum(),
        "cost_bps": groups["weighted"].sum() / groups["size"].sum(),
    })
