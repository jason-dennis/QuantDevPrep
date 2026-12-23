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


def positions(z: pd.Series, enter: float, leave: float) -> pd.Series:
    """1 if we own the pair, -1 if we have sold it, 0 for nothing."""
    result = []
    position = 0
    for value in z.to_numpy(float):
        # A comparison with NaN is false, so the position stays.
        if (position == 1 and value >= -leave) or (position == -1 and value <= leave):
            position = 0
        if position == 0:
            if value >= enter:
                position = -1
            elif value <= -enter:
                position = 1
        result.append(position)
    return pd.Series(result, index=z.index, dtype=int)


def pair_profit(x: pd.Series, y: pd.Series, window: int, enter: float, leave: float) -> pd.Series:
    """The profit of every day, if we act on the day after the signal."""
    table = _common(x, y)
    held = positions(z_scores(x, y, window), enter, leave).shift(1, fill_value=0)
    beta = pd.Series(np.nan, index=table.index)
    for i in np.flatnonzero(held.to_numpy()):
        if held.iloc[i] != held.iloc[i - 1]:
            # The line that led to this position: the window before the signal day
            beta.iloc[i] = fit_line(table["x"].iloc[i - 1 - window:i - 1], table["y"].iloc[i - 1 - window:i - 1])[1]
    beta = beta.ffill()
    moves = table.diff()
    return (held * (moves["y"] - beta * moves["x"])).where(held != 0, 0.0)
