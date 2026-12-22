import pandas as pd


def _ranked(data: pd.DataFrame) -> pd.DataFrame:
    """Every share with its adjusted signal, its place on this day and the size of the groups."""
    average = data.groupby(["date", "sector"])["signal"].transform("mean")
    table = data.assign(adjusted=data["signal"] - average).sort_values(["date", "adjusted", "symbol"])
    days = table.groupby("date")
    shares = days["symbol"].transform("size")
    return table.assign(place=days.cumcount(), shares=shares, group=(shares // 5).clip(lower=1))


def factor_report(data: pd.DataFrame) -> pd.DataFrame:
    """For every day, the number of shares and the return of the best minus the worst fifth."""
    table = _ranked(data)
    low = table[table["place"] < table["group"]]
    high = table[table["place"] >= table["shares"] - table["group"]]
    return pd.DataFrame({
        "shares": table.groupby("date").size(),
        "spread": high.groupby("date")["next_return"].mean() - low.groupby("date")["next_return"].mean(),
    })
