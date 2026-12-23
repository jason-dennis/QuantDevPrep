import pandas as pd


def run_day(true_prices, sellers, buyers, margin) -> pd.DataFrame:
    """What happens in each step of the day."""
    return pd.DataFrame(columns=["bid", "ask", "stock", "cash", "wealth"])
