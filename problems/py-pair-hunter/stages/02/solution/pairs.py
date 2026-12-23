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


def z_scores(x: pd.Series, y: pd.Series, window: int) -> pd.Series:
    """How far y is from the line of the `window` days before, in standard deviations."""
    table = _common(x, y)
    result = pd.Series(np.nan, index=table.index)
    if len(table) <= window:
        return result
    # One row for every day after the first window, with the days before it.
    xs = np.lib.stride_tricks.sliding_window_view(table["x"].to_numpy(float), window)[:-1]
    ys = np.lib.stride_tricks.sliding_window_view(table["y"].to_numpy(float), window)[:-1]
    x_mean = xs.mean(axis=1)
    y_mean = ys.mean(axis=1)
    dx = xs - x_mean[:, None]
    dy = ys - y_mean[:, None]
    varies = xs.max(axis=1) > xs.min(axis=1)
    with np.errstate(divide="ignore", invalid="ignore"):
        beta = (dx * dy).sum(axis=1) / (dx * dx).sum(axis=1)
        errors = dy - beta[:, None] * dx
        spread = np.sqrt((errors * errors).sum(axis=1) / (window - 2))
        distance = table["y"].to_numpy()[window:] - y_mean - beta * (table["x"].to_numpy()[window:] - x_mean)
        z = distance / spread
    # A perfect line has only rounding errors.
    usable = varies & (spread > 1e-9 * np.maximum(1.0, np.abs(y_mean)))
    result.iloc[window:] = np.where(usable, z, np.nan)
    return result
