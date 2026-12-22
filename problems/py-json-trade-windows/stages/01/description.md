# The story

Every evening, another team sends us a JSON file with the trades of the last weeks. We want to use the data, but the file is not perfect. Some records are incomplete, some have impossible values, and sometimes a trade is sent again with a correction. One broken record must not stop the program.

# The file

```
{
  "exchange": "XYZ",
  "trades": [
    {"id": "t1", "symbol": "ABC",
     "time": "2026-03-02T09:30:00Z",
     "price": 101.5, "quantity": 200},
    {"id": "t2", "symbol": "ABC",
     "time": "2026-03-02T11:30:00+01:00",
     "price": "99.75", "quantity": 50}
  ]
}
```

The key `trades` always exists, and its value is always a list. The other keys at the top are not interesting for us.

# What to build

The class `Trade` is already in the file. You must not change its fields.

- `load_trades(text)` returns a list of `Trade` objects. `text` is the content of the file as one string. If it is not valid JSON at all, the function raises a `ValueError`. The function `json.loads` already does this.

# When is a record valid?

- `id` and `symbol` are texts that are not empty.
- `time` is a text in ISO format with a time zone. The zone is `Z`, which means UTC, or an offset such as `+01:00`. A time without a zone is not valid.
- `price` is a number larger than 0, or a text that contains such a number, for example `"99.75"`. Infinity and NaN are not valid.
- `quantity` is a whole number larger than 0. A text or a number such as `2.0` is not valid here.
- `true` and `false` are never valid numbers. Be careful, because in Python `True` is also an `int`.

If anything is missing or not valid, ignore the whole record. An entry in the list can also be something that is not an object at all, for example `null` or a number. Additional keys in a record are fine.

# The rules

- `time` in the result is always converted to UTC.
- If several valid records have the same `id`, the last one in the file counts. If a broken record has the same `id` as a valid one, only the valid one counts.
- The result is ordered by time. Trades with the same time are ordered by `id`.

# Example

For the file above, the result has two trades:

```
Trade("t1", "ABC", 09:30 UTC, 101.5, 200)
Trade("t2", "ABC", 10:30 UTC, 99.75, 50)
```

11:30 in the zone +01:00 is 10:30 in UTC.

# What I will ask

- Is it right to ignore broken records silently? What would you do in a real system?
- The file has 20 GB. What do you change?
