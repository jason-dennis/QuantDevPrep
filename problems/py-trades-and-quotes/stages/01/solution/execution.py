import pandas as pd


def add_quotes(trades: pd.DataFrame, quotes: pd.DataFrame) -> pd.DataFrame:
    """The trades with two more columns: bid and ask at the time of the trade."""
    # Stable, so that of several quotes at the same time the last one stays last.
    right = quotes[["time", "symbol", "bid", "ask"]].sort_values("time", kind="stable")
    left = trades[["time", "symbol"]].assign(row=range(len(trades))).sort_values("time", kind="stable")
    joined = pd.merge_asof(left, right, on="time", by="symbol")
    joined = joined.sort_values("row")
    return trades.assign(bid=joined["bid"].to_numpy(), ask=joined["ask"].to_numpy())
