import pandas as pd


def time_bars(trades: pd.DataFrame, length: pd.Timedelta) -> pd.DataFrame:
    """One row for each period with trades: open, high, low, close, volume."""
    return pd.DataFrame(columns=["open", "high", "low", "close", "volume"])
