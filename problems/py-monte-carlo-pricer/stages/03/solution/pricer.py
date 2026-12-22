from dataclasses import dataclass

import numpy as np


@dataclass(frozen=True)
class Estimate:
    price: float
    error: float  # the standard error of the price


def _estimate(samples: np.ndarray) -> Estimate:
    """The average of independent samples and its standard error."""
    return Estimate(float(samples.mean()), float(samples.std(ddof=1) / np.sqrt(len(samples))))


def _final_prices(spot: float, rate: float, volatility: float, years: float, normals: np.ndarray) -> np.ndarray:
    return spot * np.exp((rate - volatility ** 2 / 2) * years + volatility * np.sqrt(years) * normals)


def _call_values(prices: np.ndarray, strike: float, rate: float, years: float) -> np.ndarray:
    """What the payments at the end are worth today."""
    return np.exp(-rate * years) * np.maximum(prices - strike, 0.0)


def price_call(spot: float, strike: float, rate: float, volatility: float, years: float,
               normals: np.ndarray) -> Estimate:
    """The price of a European call option, with one random number per simulation."""
    prices = _final_prices(spot, rate, volatility, years, normals)
    return _estimate(_call_values(prices, strike, rate, years))


def simulate_paths(spot: float, rate: float, volatility: float, years: float, normals: np.ndarray) -> np.ndarray:
    """One row per simulation and one column per point in time, beginning with today."""
    paths, steps = normals.shape
    dt = years / steps
    changes = (rate - volatility ** 2 / 2) * dt + volatility * np.sqrt(dt) * normals
    logs = np.concatenate([np.zeros((paths, 1)), np.cumsum(changes, axis=1)], axis=1)
    return spot * np.exp(logs)


def price_asian_call(spot: float, strike: float, rate: float, volatility: float, years: float,
                     normals: np.ndarray) -> Estimate:
    """A call option on the average price of all steps."""
    average = simulate_paths(spot, rate, volatility, years, normals)[:, 1:].mean(axis=1)
    return _estimate(_call_values(average, strike, rate, years))


def price_barrier_call(spot: float, strike: float, barrier: float, rate: float, volatility: float, years: float,
                       normals: np.ndarray) -> Estimate:
    """A call option that is worth nothing if the price ever reaches the barrier."""
    paths = simulate_paths(spot, rate, volatility, years, normals)
    alive = paths.max(axis=1) < barrier
    return _estimate(np.where(alive, _call_values(paths[:, -1], strike, rate, years), 0.0))


def price_call_antithetic(spot: float, strike: float, rate: float, volatility: float, years: float,
                          normals: np.ndarray) -> Estimate:
    """Uses every random number twice, with both signs."""
    first, second = (
        _call_values(_final_prices(spot, rate, volatility, years, z), strike, rate, years) for z in (normals, -normals)
    )
    # The two values of a pair are not independent, but the pairs are.
    return _estimate((first + second) / 2)


def price_asian_call_control(spot: float, strike: float, rate: float, volatility: float, years: float,
                             normals: np.ndarray) -> Estimate:
    """Corrects the result with the final price, whose average we know exactly."""
    paths = simulate_paths(spot, rate, volatility, years, normals)
    values = _call_values(paths[:, 1:].mean(axis=1), strike, rate, years)
    control = np.exp(-rate * years) * paths[:, -1]
    distance = control - control.mean()
    factor = distance @ (values - values.mean()) / (distance @ distance)
    # Today's value of the future price is today's price.
    return _estimate(values - factor * (control - spot))
