import pandas as pd


def run_day(true_prices, sellers, buyers, margin, lean=0.0, limit=None) -> pd.DataFrame:
    """What happens in each step of the day."""
    if margin <= 0 or not len(true_prices) == len(sellers) == len(buyers):
        raise ValueError("wrong margin or different lengths")
    if lean < 0 or (limit is not None and limit < 0):
        raise ValueError("lean and limit cannot be negative")
    stock = 0
    cash = 0.0
    rows = []
    for price, seller, buyer in zip(true_prices, sellers, buyers):
        middle = price - lean * stock
        bid, ask = middle - margin, middle + margin
        bought = seller is not None and seller <= bid and (limit is None or stock < limit)
        sold = buyer is not None and buyer >= ask and (limit is None or stock > -limit)
        stock += bought - sold
        cash += sold * ask - bought * bid
        rows.append((bid, ask, stock, cash, cash + stock * price))
    return pd.DataFrame(rows, columns=["bid", "ask", "stock", "cash", "wealth"])
