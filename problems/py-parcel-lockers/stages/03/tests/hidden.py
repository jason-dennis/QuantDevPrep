import random

from lockers import ParcelStation
from qdp_test import check, check_eq


def test_same_name_again():
    s = ParcelStation({"A": 1})
    s.store(0, "p", 1, 10)
    s.collect(1, "p")
    s.store(2, "p", 1)
    check_eq(s.returned(500), [])
    check_eq(s.collect(501, "p"), True)
    s.store(502, "p", 1, 10)
    s.collect(503, "p")
    s.store(504, "p", 1, 100)
    check_eq(s.returned(603), [])
    check_eq(s.returned(604), ["p"])
    s.store(604, "p", 1, 1)
    check_eq(s.returned(605), ["p", "p"])


def test_compare_with_a_simple_simulation():
    rng = random.Random(3)
    for _ in range(30):
        sizes = {f"L{i}": rng.randrange(1, 5) for i in range(5)}
        s = ParcelStation(sizes)
        inside, back, used, number, now = {}, [], dict.fromkeys(sizes, 0), 0, 0
        for _ in range(150):
            now += rng.randrange(0, 6)
            for end, _, parcel in sorted((e, n, p) for p, (_, e, n) in inside.items() if e is not None and e <= now):
                back.append(parcel)
                del inside[parcel]
            parcel, choice = f"p{rng.randrange(9)}", rng.random()
            if choice < 0.5:
                size, keep = rng.randrange(1, 6), rng.choice([None, 1, 5, 20])
                taken = {locker for locker, _, _ in inside.values()}
                free = [(z, n) for n, z in sizes.items() if n not in taken and z >= size]
                expected = min(free)[1] if free and parcel not in inside else None
                check_eq(s.store(now, parcel, size, keep), expected)
                if expected:
                    number += 1
                    inside[parcel] = (expected, None if keep is None else now + keep, number)
                    used[expected] += 1
            elif choice < 0.8:
                check_eq(s.collect(now, parcel), inside.pop(parcel, None) is not None)
            elif choice < 0.9:
                check_eq(s.returned(now), back)
            else:
                names = sorted(used, key=lambda n: (-used[n], n))
                check_eq(s.most_used(now, 5), [f"{n}({used[n]})" for n in names])


def test_many_calls():
    s = ParcelStation({f"L{i}": 1 for i in range(20)})
    stored = 0
    for time in range(200_000):
        stored += s.store(time, f"p{time}", 1, 10) is not None
    check(stored == 200_000)
    check_eq(len(s.returned(200_000)), 199_991)
