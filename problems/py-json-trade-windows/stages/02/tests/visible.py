from datetime import date, datetime, timezone

from qdp_test import check_eq, check_raises
from trade_windows import Trade, Window, summarize


def trade(id, symbol, month, day, price, quantity, hour=12):
    return Trade(id, symbol, datetime(2026, month, day, hour, tzinfo=timezone.utc), price, quantity)


def test_example():
    trades = [trade("1", "ABC", 3, 2, 100.0, 10), trade("2", "ABC", 3, 4, 104.0, 30), trade("3", "XYZ", 3, 5, 50.0, 5)]
    check_eq(summarize(trades, 3), [
        Window("ABC", date(2026, 3, 2), date(2026, 3, 4), 2, 40, 103.0),
        Window("XYZ", date(2026, 3, 5), date(2026, 3, 7), 1, 5, 50.0),
    ])


def test_no_trades():
    check_eq(summarize([], 7), [])


def test_bad_length():
    check_raises(ValueError, summarize, [], 0)
