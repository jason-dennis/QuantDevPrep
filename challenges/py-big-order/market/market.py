"""One day on which a large order has to be sold."""

import math

import numpy as np

MINUTES = 390
SHARES = 200_000


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    # A lot is traded in the morning and in the evening, and little at noon.
    clock = np.linspace(-1, 1, MINUTES)
    usual = 3_000 + 9_000 * clock**2
    busy = rng.lognormal(0, 0.4)
    volume = usual * busy * rng.lognormal(0, 0.35, MINUTES)
    # The price is a random walk plus short waves that come back to zero.
    walk = np.cumsum(rng.normal(0, 0.02, MINUTES))
    noise = rng.normal(0, 0.05, MINUTES)
    wave = np.zeros(MINUTES)
    for i in range(1, MINUTES):
        wave[i] = 0.93 * wave[i - 1] + noise[i]
    free_price = 100 + walk + wave

    strategy = make_strategy(SHARES, MINUTES)
    left = SHARES
    money = 0.0
    pressed = 0.0  # how far we have pushed the price down for the rest of the day
    chart = []
    worst = 0.0
    for minute in range(MINUTES):
        price = free_price[minute] - pressed
        wanted = strategy.sell(minute, float(price), float(volume[minute - 1]) if minute else 0.0, left)
        if wanted != int(wanted) or wanted < 0:
            raise ValueError("sell must return a whole number of at least 0")
        size = min(int(wanted), left)
        if size:
            # Half of the spread, and more if we are a large part of everything that is traded.
            slip = 0.01 + 0.15 * math.sqrt(size / volume[minute])
            money += size * (price - slip)
            pressed += 0.004 * size / volume[minute]
            worst = max(worst, size / volume[minute])
            left -= size
        chart.append((SHARES - left) / SHARES * 100)
    # What is left has to go at a terrible price.
    money += left * (free_price[-1] - pressed - 2)
    average = money / SHARES
    fair = float(free_price.mean())
    return {
        "result": (average / fair - 1) * 10_000,
        "details": {"Average price": average, "Fair price": fair, "Left at the end": left,
                    "Largest part of a minute in %": worst * 100},
        "chart": chart[::2],
    }
