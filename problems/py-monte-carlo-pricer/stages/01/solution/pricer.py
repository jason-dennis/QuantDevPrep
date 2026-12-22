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
