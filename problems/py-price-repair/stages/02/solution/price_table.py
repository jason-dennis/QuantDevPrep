import pandas as pd


def to_table(rows: pd.DataFrame) -> pd.DataFrame:
    """One row for every weekday and one column for every symbol."""
    rows = rows[rows["date"].dt.dayofweek < 5]
    if rows.empty:
        return pd.DataFrame()
    symbols = sorted(rows["symbol"].unique())
    days = pd.bdate_range(rows["date"].min(), rows["date"].max())
    # Repeated rows first: the last row counts, also if its price is not valid.
    rows = rows.drop_duplicates(["date", "symbol"], keep="last")
    table = rows.pivot(index="date", columns="symbol", values="close")
    table = table.reindex(index=days, columns=symbols).astype(float)
    return table.where(table > 0)


def daily_returns(table: pd.DataFrame, max_gap: int = 0) -> pd.DataFrame:
    """The return of every day compared with the last known price."""
    if max_gap < 0:
        raise ValueError("max_gap must not be negative")
    # The fill stops after max_gap days, so after a longer gap there is no last price.
    last = table.ffill(limit=max_gap) if max_gap > 0 else table
    return table / last.shift(1) - 1
