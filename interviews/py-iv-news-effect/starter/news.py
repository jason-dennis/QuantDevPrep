import pandas as pd


def event_returns(prices: pd.DataFrame, events: pd.DataFrame, before: int, after: int) -> pd.DataFrame:
    """For each event, the returns of its share around the event, without the market."""
    return pd.DataFrame()
