"""One sold option, 40 days, and 400 different futures at the same time."""

import math

import numpy as np

DAYS = 40
PER_DAY = 6  # how often you can trade each day
PATHS = 400
VOLATILITY = 0.30  # per year
YEAR = 252
STRIKE = 100.0
SHARES = 100  # one option is about this many shares
FEE = 0.002  # of the traded value


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    steps = DAYS * PER_DAY
    year = 1 / YEAR / PER_DAY
    # The volatility is only right on average. Some days are calm, and some are wild.
    daily = np.repeat(rng.lognormal(-0.045, 0.3, (PATHS, DAYS)), PER_DAY, axis=1) * VOLATILITY
    log_moves = daily * math.sqrt(year) * rng.normal(0, 1, (PATHS, steps)) - daily**2 * year / 2
    start = rng.uniform(94, 106)
    price = start * np.exp(np.column_stack([np.zeros(PATHS), np.cumsum(log_moves, axis=1)]))

    strategy = make_strategy(STRIKE, VOLATILITY)
    shares = np.zeros(PATHS)
    money = np.zeros(PATHS)
    fees = np.zeros(PATHS)
    trades = 0
    for step in range(steps):
        now = price[:, step].copy()
        target = np.asarray(strategy.hedge(now, (steps - step) * year, shares.copy()), dtype=float)
        if target.shape != (PATHS,) or not np.isfinite(target).all():
            raise ValueError(f"hedge must return {PATHS} numbers")
        if (np.abs(target) > 2 * SHARES).any():
            raise ValueError(f"more than {2 * SHARES} shares")
        change = target - shares
        trades += int((change != 0).sum())
        cost = np.abs(change) * now * FEE
        fees += cost
        money -= change * now + cost
        shares = target
    # At the end, we pay what the option is worth, and sell the shares.
    end = price[:, -1]
    money += shares * end - np.maximum(end - STRIKE, 0) * SHARES
    # What we have got for the option does not depend on the strategy. So only the
    # fees and the uncertainty count.
    risk = float(money.std())
    return {
        "result": -(float(fees.mean()) + risk),
        "details": {"Fees": float(fees.mean()), "Uncertainty": risk, "Trades per option": trades / PATHS,
                    "Worst case below the average": float(money.mean() - money.min())},
        "chart": np.sort(money - money.mean())[::2].tolist(),
    }
