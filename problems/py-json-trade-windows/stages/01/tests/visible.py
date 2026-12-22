import json
from datetime import datetime, timezone

from qdp_test import check_eq, check_raises
from trade_windows import Trade, load_trades


def record(**changes):
    values = {"id": "t1", "symbol": "ABC", "time": "2026-03-02T09:30:00Z", "price": 101.5, "quantity": 200}
    return {**values, **changes}


def load(*records):
    return load_trades(json.dumps({"exchange": "XYZ", "trades": list(records)}))


def test_example():
    trades = load(record(), record(id="t2", time="2026-03-02T11:30:00+01:00", price="99.75", quantity=50))
    check_eq(trades, [
        Trade("t1", "ABC", datetime(2026, 3, 2, 9, 30, tzinfo=timezone.utc), 101.5, 200),
        Trade("t2", "ABC", datetime(2026, 3, 2, 10, 30, tzinfo=timezone.utc), 99.75, 50),
    ])


def test_broken_records():
    missing = record()
    del missing["price"]
    check_eq(load(missing, record(price=-1), record(quantity="5"), record(time="yesterday"), None), [])


def test_corrections():
    trades = load(record(), record(price=102), record(price=0))
    check_eq([t.price for t in trades], [102])


def test_not_json():
    check_raises(ValueError, load_trades, "{")
