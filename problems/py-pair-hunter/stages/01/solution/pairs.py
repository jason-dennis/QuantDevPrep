import numpy as np
import pandas as pd


def _common(x: pd.Series, y: pd.Series) -> pd.DataFrame:
    """The dates on which both have a price, in order."""
    return pd.DataFrame({"x": x, "y": y}).dropna().sort_index()


def fit_line(x: pd.Series, y: pd.Series) -> tuple[float, float]:
    """alpha and beta of the best line y = alpha + beta * x."""
    table = _common(x, y)
    if len(table) < 2 or table["x"].max() == table["x"].min():
        return float("nan"), float("nan")
    dx = table["x"] - table["x"].mean()
    beta = float((dx * (table["y"] - table["y"].mean())).sum() / (dx * dx).sum())
    return float(table["y"].mean() - beta * table["x"].mean()), beta
