from datetime import date, datetime, timedelta, timezone

from qdp_test import check_close, check_eq, check_raises
from trade_windows import Trade, summarize


def trade(id, symbol, time, price=10.0, quantity=1):
    return Trade(id, symbol, time.replace(tzinfo=timezone.utc), price, quantity)


def test_windows_start_with_the_earliest_symbol():
    trades = [trade("2", "B", datetime(2026, 1, 5)), trade("1", "Z", datetime(2025, 12, 31, 23, 59)),
              trade("3", "B", datetime(2026, 1, 6))]
    result = [(w.symbol, w.first_day, w.last_day) for w in summarize(trades, 6)]
    check_eq(result, [
        ("B", date(2025, 12, 31), date(2026, 1, 5)),
        ("B", date(2026, 1, 6), date(2026, 1, 11)),
        ("Z", date(2025, 12, 31), date(2026, 1, 5)),
    ])


def test_the_hour_is_not_important():
    # 23:00 and 01:00 on the next day are two different days, although only two hours are between them.
    trades = [trade("1", "A", datetime(2026, 5, 1, 23)), trade("2", "A", datetime(2026, 5, 2, 1)),
              trade("3", "A", datetime(2026, 5, 2, 23, 30))]
    check_eq([(w.first_day.day, w.trades) for w in summarize(trades, 1)], [(1, 1), (2, 2)])


def test_empty_windows_are_left_out():
    trades = [trade("1", "A", datetime(2026, 1, 1)), trade("2", "A", datetime(2026, 12, 31))]
    result = summarize(trades, 30)
    check_eq(len(result), 2)
    check_eq(result[1].first_day, date(2026, 1, 1) + timedelta(days=360))


def test_vwap_and_volume():
    trades = [trade(str(i), "A", datetime(2026, 1, 1 + i % 4), 100.0 + i, 1 + i % 7) for i in range(200)]
    whole = summarize(trades, 4)[0]
    check_eq((whole.trades, whole.volume), (200, sum(t.quantity for t in trades)))
    check_close(whole.vwap, sum(t.price * t.quantity for t in trades) / whole.volume)
    check_eq(sum(w.volume for w in summarize(trades, 1)), whole.volume)


def test_negative_length():
    check_raises(ValueError, summarize, [trade("1", "A", datetime(2026, 1, 1))], -1)
