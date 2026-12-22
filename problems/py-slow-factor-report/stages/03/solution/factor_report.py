import numpy as np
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


def turnover(data: pd.DataFrame) -> pd.Series:
    """For every day, the part of the best fifth that was not in it on the day before."""
    table = _ranked(data)
    high = table.loc[table["place"] >= table["shares"] - table["group"], ["date", "symbol"]]
    days = np.sort(data["date"].unique())
    number = np.searchsorted(days, high["date"].to_numpy())
    # A share was there before if the same symbol is in the list with the previous number.
    members = pd.MultiIndex.from_arrays([number, high["symbol"]])
    before = pd.MultiIndex.from_arrays([number - 1, high["symbol"]])
    new = pd.Series(~before.isin(members), index=high["date"]).astype(float)
    result = new.groupby(level=0).mean()
    result.iloc[:1] = np.nan
    return result


def information_coefficient(data: pd.DataFrame) -> pd.Series:
    """For every day, the rank correlation of the adjusted signal and the next return."""
    table = _ranked(data)
    days = table.groupby("date")
    x = days["adjusted"].rank()
    y = days["next_return"].rank()
    key = table["date"]
    x = x - x.groupby(key).transform("mean")
    y = y - y.groupby(key).transform("mean")
    sums = pd.DataFrame({"xy": x * y, "xx": x * x, "yy": y * y}).groupby(key).sum()
    # If all values of a day are equal, this is 0 / 0, which is NaN.
    return sums["xy"] / np.sqrt(sums["xx"] * sums["yy"])
