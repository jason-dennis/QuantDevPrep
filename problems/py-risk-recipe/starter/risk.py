import numpy as np
import pandas as pd


def covariance(returns: pd.DataFrame, half_life: float) -> pd.DataFrame:
    """Covariances in which recent days count more."""
    return pd.DataFrame(np.nan, index=returns.columns, columns=returns.columns)
