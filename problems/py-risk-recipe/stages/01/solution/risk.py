import numpy as np
import pandas as pd


def covariance(returns: pd.DataFrame, half_life: float) -> pd.DataFrame:
    """Covariances in which recent days count more."""
    if half_life <= 0:
        raise ValueError("half_life must be larger than 0")
    complete = returns.dropna()
    if len(complete) < 2:
        raise ValueError("there are fewer than 2 complete days")
    values = complete.to_numpy(float)
    age = np.arange(len(values))[::-1]
    weights = 0.5 ** (age / half_life)
    weights = weights / weights.sum()
    centered = values - weights @ values
    result = (centered * weights[:, None]).T @ centered
    result = (result + result.T) / 2
    return pd.DataFrame(result, index=returns.columns, columns=returns.columns)
