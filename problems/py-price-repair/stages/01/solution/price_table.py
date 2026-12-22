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
