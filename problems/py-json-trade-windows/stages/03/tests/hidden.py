import random
from datetime import datetime, timedelta, timezone

from qdp_test import check_eq
from trade_windows import Trade, busiest_window, rolling_volume

START = datetime(2026, 3, 2, tzinfo=timezone.utc)


def test_compare_with_a_simple_search():
    rng = random.Random(1)
    for _ in range(60):
        trades = [Trade(str(i), rng.choice("AB"), START + timedelta(seconds=rng.randrange(60)), 1.0, rng.randrange(1, 9))
                  for i in range(rng.randrange(40))]
        length = timedelta(seconds=rng.randrange(1, 30))
        mine = [t for t in trades if t.symbol == "A"]
        expected = [(end, sum(t.quantity for t in mine if end - length < t.time <= end))
                    for end in sorted({t.time for t in mine})]
        check_eq(rolling_volume(trades, "A", length), expected)
        best = max((v for _, v in expected), default=None)
        check_eq(busiest_window(trades, "A", length), next((p for p in expected if p[1] == best), None))


def test_across_midnight():
    trades = [Trade("1", "A", START - timedelta(minutes=5), 1.0, 7), Trade("2", "A", START + timedelta(minutes=5), 1.0, 8)]
    check_eq(rolling_volume(trades, "A", timedelta(minutes=11))[-1][1], 15)
    check_eq(rolling_volume(trades, "A", timedelta(minutes=10))[-1][1], 8)


def test_input_is_not_changed():
    trades = [Trade("1", "A", START + timedelta(1), 1.0, 7), Trade("2", "A", START, 1.0, 8)]
    copy = list(trades)
    rolling_volume(trades, "A", timedelta(1))
    check_eq(trades, copy)
