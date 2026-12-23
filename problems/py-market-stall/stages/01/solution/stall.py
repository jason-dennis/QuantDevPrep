import pandas as pd


def run_day(true_prices, sellers, buyers, margin) -> pd.DataFrame:
    """What happens in each step of the day."""
    if margin <= 0 or not len(true_prices) == len(sellers) == len(buyers):
        raise ValueError("wrong margin or different lengths")
    stock = 0
    cash = 0.0
    rows = []
    for price, seller, buyer in zip(true_prices, sellers, buyers):
        bid, ask = price - margin, price + margin
        bought = seller is not None and seller <= bid
        sold = buyer is not None and buyer >= ask
        stock += bought - sold
        cash += sold * ask - bought * bid
        rows.append((bid, ask, stock, cash, cash + stock * price))
    return pd.DataFrame(rows, columns=["bid", "ask", "stock", "cash", "wealth"])
