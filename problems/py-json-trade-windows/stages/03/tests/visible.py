from datetime import datetime, timedelta, timezone

from qdp_test import check_eq, check_raises
from trade_windows import Trade, busiest_window, rolling_volume

START = datetime(2026, 3, 2, 9, tzinfo=timezone.utc)


def trades_at(*entries, symbol="ABC"):
    return [Trade(f"{symbol}{i}", symbol, START + timedelta(minutes=m), 100.0, q) for i, (m, q) in enumerate(entries)]


def minutes(pairs):
    return [((time - START) // timedelta(minutes=1), volume) for time, volume in pairs]


def test_example():
    trades = trades_at((0, 10), (30, 20), (60, 5), (60, 5))
    check_eq(minutes(rolling_volume(trades, "ABC", timedelta(hours=1))), [(0, 10), (30, 30), (60, 30)])
    check_eq(busiest_window(trades, "ABC", timedelta(hours=1)), (START + timedelta(minutes=30), 30))


def test_unknown_symbol():
    check_eq(rolling_volume(trades_at((0, 1)), "DEF", timedelta(hours=1)), [])
    check_eq(busiest_window([], "DEF", timedelta(hours=1)), None)


def test_bad_length():
    check_raises(ValueError, rolling_volume, [], "ABC", timedelta(0))
    check_raises(ValueError, busiest_window, [], "ABC", timedelta(minutes=-1))


def test_many_trades():
    trades = trades_at(*((i, 1) for i in range(300_000)))
    check_eq(busiest_window(trades, "ABC", timedelta(minutes=100_000))[1], 100_000)
