import json
import math
from dataclasses import dataclass
from datetime import datetime, timezone


@dataclass(frozen=True)
class Trade:
    id: str
    symbol: str
    time: datetime  # with the time zone UTC
    price: float
    quantity: int


def _text(value) -> str:
    if not isinstance(value, str) or not value:
        raise ValueError("not a text")
    return value


def _time(value) -> datetime:
    time = datetime.fromisoformat(_text(value))
    if time.tzinfo is None:
        raise ValueError("no time zone")
    return time.astimezone(timezone.utc)


def _price(value) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float, str)):
        raise ValueError("not a number")
    price = float(value)
    if not math.isfinite(price) or price <= 0:
        raise ValueError("not a valid price")
    return price


def _quantity(value) -> int:
    # A bool is an int in Python.
    if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
        raise ValueError("not a valid quantity")
    return value


def _parse(record) -> Trade | None:
    """The trade, or None if anything in the record is wrong."""
    try:
        return Trade(
            id=_text(record["id"]),
            symbol=_text(record["symbol"]),
            time=_time(record["time"]),
            price=_price(record["price"]),
            quantity=_quantity(record["quantity"]),
        )
    except (KeyError, TypeError, ValueError, OverflowError):
        return None


def load_trades(text: str) -> list[Trade]:
    """All valid trades in this JSON text, ordered by time and then by id."""
    by_id = {}
    for record in json.loads(text)["trades"]:
        trade = _parse(record)
        if trade is not None:
            by_id[trade.id] = trade  # a later record is a correction
    return sorted(by_id.values(), key=lambda t: (t.time, t.id))
