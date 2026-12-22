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
