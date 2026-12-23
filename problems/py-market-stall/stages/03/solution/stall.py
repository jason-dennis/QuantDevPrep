import numpy as np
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


def compare_rules(
    rules, days=2000, steps=200, move=0.1, chance=0.5, patience=0.2, seed=0,
) -> pd.DataFrame:
    """Simulates the same days with each rule."""
    if days < 2 or steps < 1:
        raise ValueError("too few days or steps")
    rng = np.random.default_rng(seed)
    # Drawn once, so that every rule sees exactly the same days.
    moves = rng.normal(0, move, (steps, days))
    # How far a customer goes away from the true price. Nobody comes: minus infinity.
    seller_reach = np.where(rng.random((steps, days)) < chance, rng.exponential(patience, (steps, days)), -np.inf)
    buyer_reach = np.where(rng.random((steps, days)) < chance, rng.exponential(patience, (steps, days)), -np.inf)
    results = []
    for margin, lean, limit in rules:
        price = np.zeros(days)
        stock = np.zeros(days)
        cash = np.zeros(days)
        largest = np.zeros(days)
        for step in range(steps):
            middle = price - lean * stock
            bid, ask = middle - margin, middle + margin
            bought = (price - seller_reach[step] <= bid) & (stock < limit)
            sold = (price + buyer_reach[step] >= ask) & (stock > -limit)
            cash += sold * ask - bought * bid
            stock += bought.astype(float) - sold
            largest = np.maximum(largest, np.abs(stock))
            price = price + moves[step]
        # The last move of the price also counts.
        wealth = cash + stock * price
        results.append((margin, lean, limit, wealth.mean(), wealth.std(ddof=1), (wealth < 0).mean(), largest.mean()))
    return pd.DataFrame(results, columns=["margin", "lean", "limit", "mean", "deviation", "loss", "largest_stock"])
