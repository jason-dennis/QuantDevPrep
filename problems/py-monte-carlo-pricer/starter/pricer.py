from dataclasses import dataclass

import numpy as np


@dataclass(frozen=True)
class Estimate:
    price: float
    error: float  # the standard error of the price


def price_call(spot: float, strike: float, rate: float, volatility: float, years: float,
               normals: np.ndarray) -> Estimate:
    """The price of a European call option, with one random number per simulation."""
    return Estimate(0.0, 0.0)
