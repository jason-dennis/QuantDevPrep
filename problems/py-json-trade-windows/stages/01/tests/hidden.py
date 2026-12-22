import json
from datetime import timedelta

from qdp_test import check, check_eq
from trade_windows import load_trades


def record(**changes):
    values = {"id": "t1", "symbol": "ABC", "time": "2026-03-02T09:30:00Z", "price": 101.5, "quantity": 200}
    return {**values, **changes}


def load(*records):
    return load_trades(json.dumps({"trades": list(records)}))


def test_every_wrong_value():
    wrong = {
        "id": [None, "", 7, True],
        "symbol": [None, "", 3, ["ABC"]],
        "time": [None, "", 1772443800, "2026-03-02", "2026-03-02T09:30:00", "2026-13-02T09:30:00Z"],
        "price": [None, "", "abc", 0, "0", -2.5, True, float("nan"), float("inf"), "inf", "nan", [1], {}],
        "quantity": [None, 0, -5, 2.0, 1.5, "200", True, [1]],
    }
    for key, values in wrong.items():
        for value in values:
            check_eq((key, value, load(record(**{key: value}))), (key, value, []))
        short = record()
        del short[key]
        check_eq(load(short), [])


def test_entries_that_are_not_objects():
    check_eq(len(load(None, 5, "text", [], {}, True, record())), 1)


def test_order():
    trades = load(
        record(id="b"), record(id="c", time="2026-03-02T09:29:59.5Z"), record(id="a"),
        record(id="d", time="2026-03-02T04:00:00-05:00"),
    )
    check_eq([t.id for t in trades], ["d", "c", "a", "b"])


def test_correction_changes_the_order():
    trades = load(record(id="a"), record(id="b", time="2026-03-02T10:00:00Z"),
                  record(id="a", time="2026-03-02T11:00:00Z", symbol="DEF"))
    check_eq([(t.id, t.symbol) for t in trades], [("b", "ABC"), ("a", "DEF")])


def test_types_and_zone():
    trade = load(record(price="7", time="2026-03-01T23:30:00-02:00", extra={"x": 1}))[0]
    check(type(trade.price) is float)
    check(type(trade.quantity) is int)
    check_eq(trade.time.utcoffset(), timedelta(0))
    check_eq(trade.time.isoformat(), "2026-03-02T01:30:00+00:00")


def test_empty_list():
    check_eq(load(), [])


def test_many_records():
    trades = load(*(record(id=f"t{i % 60_000}", price=1 + i) for i in range(100_000)))
    check_eq(len(trades), 60_000)
    check_eq(max(t.price for t in trades), 100_000)
