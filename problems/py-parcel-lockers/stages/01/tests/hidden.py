import random

from lockers import ParcelStation
from qdp_test import check_eq


def test_names_are_compared_as_text():
    s = ParcelStation({"10": 5, "9": 5, "b": 5, "B": 5})
    check_eq([s.store(1, f"p{i}", 5) for i in range(4)], ["10", "9", "B", "b"])


def test_name_is_used_again():
    s = ParcelStation({"A": 5, "B": 5})
    s.store(1, "p", 5)
    s.store(1, "q", 5)
    s.collect(1, "p")
    check_eq(s.store(1, "p", 5), "A")
    check_eq(s.collect(1, "q"), True)
    check_eq(s.collect(1, "unknown"), False)


def test_dictionary_is_copied():
    sizes = {"A": 5}
    s = ParcelStation(sizes)
    sizes["A"] = 1
    sizes["B"] = 9
    check_eq((s.store(1, "p", 5), s.store(1, "q", 5)), ("A", None))


def test_compare_with_a_simple_search():
    rng = random.Random(1)
    sizes = {f"L{i}": rng.randrange(1, 9) for i in range(30)}
    s = ParcelStation(sizes)
    inside = {}
    for time in range(3_000):
        parcel = f"p{rng.randrange(60)}"
        if rng.random() < 0.6:
            size = rng.randrange(1, 10)
            free = [(z, n) for n, z in sizes.items() if n not in inside.values() and z >= size]
            expected = min(free)[1] if free and parcel not in inside else None
            check_eq(s.store(time, parcel, size), expected)
            if expected:
                inside[parcel] = expected
        else:
            check_eq(s.collect(time, parcel), inside.pop(parcel, None) is not None)
