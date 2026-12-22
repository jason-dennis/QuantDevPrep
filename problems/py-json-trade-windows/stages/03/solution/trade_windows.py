import json
import math
from dataclasses import dataclass
from collections import deque
from datetime import date, datetime, timedelta, timezone


@dataclass(frozen=True)
class Trade:
    id: str
    symbol: str
    time: datetime  # with the time zone UTC
    price: float
    quantity: int


@dataclass(frozen=True)
class Window:
    symbol: str
    first_day: date
    last_day: date
    trades: int
    volume: int
    vwap: float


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


def summarize(trades: list[Trade], days: int) -> list[Window]:
    """One entry for every symbol and every window of this many days with trades."""
    if days < 1:
        raise ValueError("days must be at least 1")
    if not trades:
        return []
    start = min(t.time for t in trades).date()
    groups = {}
    for trade in trades:
        number = (trade.time.date() - start).days // days
        groups.setdefault((trade.symbol, number), []).append(trade)

    result = []
    for (symbol, number), group in sorted(groups.items()):
        first_day = start + timedelta(days=number * days)
        volume = sum(t.quantity for t in group)
        result.append(Window(
            symbol=symbol,
            first_day=first_day,
            last_day=first_day + timedelta(days=days - 1),
            trades=len(group),
            volume=volume,
            vwap=sum(t.price * t.quantity for t in group) / volume,
        ))
    return result


def rolling_volume(trades: list[Trade], symbol: str, length: timedelta) -> list[tuple[datetime, int]]:
    """For every time with a trade, the volume of the window that ends there."""
    if length <= timedelta(0):
        raise ValueError("length must be positive")
    window = deque()
    volume = 0
    result = []
    for trade in sorted((t for t in trades if t.symbol == symbol), key=lambda t: t.time):
        window.append(trade)
        volume += trade.quantity
        while window[0].time <= trade.time - length:
            volume -= window.popleft().quantity
        # Several trades at the same time belong to the same entry.
        if result and result[-1][0] == trade.time:
            result.pop()
        result.append((trade.time, volume))
    return result


def busiest_window(trades: list[Trade], symbol: str, length: timedelta) -> tuple[datetime, int] | None:
    """The end and the volume of the window with the most volume."""
    # max returns the first one if several are equal.
    return max(rolling_volume(trades, symbol, length), key=lambda entry: entry[1], default=None)
