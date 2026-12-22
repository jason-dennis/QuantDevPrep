from dataclasses import dataclass
from datetime import datetime


@dataclass(frozen=True)
class Trade:
    id: str
    symbol: str
    time: datetime  # with the time zone UTC
    price: float
    quantity: int


def load_trades(text: str) -> list[Trade]:
    """All valid trades in this JSON text, ordered by time and then by id."""
    return []
