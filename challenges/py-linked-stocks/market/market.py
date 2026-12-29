"""One period with two shares that usually move together."""

import numpy as np

STEPS = 3_000
MAX_SHARES = 100
FEE = 0.0004  # of the traded value


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    a = 100 + np.cumsum(rng.normal(0, 0.12, STEPS))
    # The relation between the two shares changes slowly.
    ratio = rng.uniform(0.6, 1.4) + np.cumsum(rng.normal(0, 0.00015, STEPS))
    shocks = rng.normal(0, 0.10, STEPS)
    speed = rng.uniform(0.01, 0.05)
    distance = np.zeros(STEPS)
    for i in range(1, STEPS):
        distance[i] = (1 - speed) * distance[i - 1] + shocks[i]
    b = 20 + ratio * a + distance

    strategy = make_strategy()
    position = np.zeros(2)
    cash = fees = traded = 0.0
    peak = drawdown = wealth = 0.0
    chart = []
    for step in range(STEPS):
        prices = np.array([a[step], b[step]])
        target = np.array(strategy.positions(float(a[step]), float(b[step])), dtype=float)
        if target.shape != (2,) or not np.isfinite(target).all() or (np.abs(target) > MAX_SHARES + 1e-9).any():
            raise ValueError(f"positions must return two numbers from -{MAX_SHARES} to {MAX_SHARES}")
        change = target - position
        cost = float(np.abs(change) @ prices) * FEE
        cash -= float(change @ prices) + cost
        fees += cost
        traded += float(np.abs(change).sum())
        position = target
        wealth = cash + float(position @ prices)
        peak = max(peak, wealth)
        drawdown = max(drawdown, peak - wealth)
        if step % 15 == 0:
            chart.append(wealth)
    return {
        "result": wealth - 0.5 * drawdown,
        "details": {"Profit": wealth, "Largest loss from a peak": drawdown, "Fees": fees, "Traded shares": traded},
        "chart": chart,
    }
