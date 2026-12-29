"""Three years with 20 shares."""

import numpy as np

DAYS = 750
STOCKS = 20
WARM_UP = 60
COST = 0.001  # of everything that is bought or sold


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    # Some shares are calm and some are wild. All follow the market, each in its own way.
    risk = rng.uniform(0.006, 0.03, STOCKS)
    beta = rng.uniform(0.3, 1.6, STOCKS)
    market = np.zeros(DAYS)
    level = 1.0
    for day in range(DAYS):
        level = min(3.0, max(0.4, level + 0.03 * (1 - level) + 0.10 * rng.normal()))
        market[day] = 0.0002 + 0.009 * level * rng.normal()
    trend = rng.normal(0, 1, STOCKS)
    returns = np.zeros((DAYS, STOCKS))
    for day in range(DAYS):
        trend = 0.985 * trend + np.sqrt(1 - 0.985**2) * rng.normal(0, 1, STOCKS)
        returns[day] = beta * market[day] + risk * (0.07 * trend + rng.normal(0, 1, STOCKS))

    strategy = make_strategy(STOCKS)
    weights = np.zeros(STOCKS)
    wealth = peak = drawdown = costs = turnover = 0.0
    chart = []
    for day in range(WARM_UP, DAYS):
        # Only the past, and a copy, so that nobody can change it.
        target = np.array(strategy.weights(returns[:day].copy()), dtype=float)
        if target.shape != (STOCKS,) or not np.isfinite(target).all():
            raise ValueError(f"weights must return {STOCKS} numbers")
        if np.abs(target).sum() > 1 + 1e-9:
            raise ValueError("the absolute weights together are larger than 1")
        change = float(np.abs(target - weights).sum())
        turnover += change
        costs += change * COST
        weights = target
        wealth += float(weights @ returns[day]) - change * COST
        peak = max(peak, wealth)
        drawdown = max(drawdown, peak - wealth)
        chart.append(wealth * 100)
    return {
        "result": (wealth - drawdown) * 100,
        "details": {"Profit in %": wealth * 100, "Largest loss from a peak in %": drawdown * 100,
                    "Costs in %": costs * 100, "Traded per day in %": turnover / (DAYS - WARM_UP) * 100},
        "chart": chart[::4],
    }
