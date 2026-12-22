import random

from lockers import ParcelStation
from qdp_test import check_eq


def test_many_things_between_two_calls():
    s = ParcelStation({"A": 1})
    s.store_or_wait(0, "p0", 1, 10)
    for i in range(1, 6):
        check_eq(s.store_or_wait(i, f"p{i}", 1, 10), None)
    check_eq(s.returned(45), ["p0", "p1", "p2", "p3"])
    check_eq(s.find(45, "p4"), "A")
    check_eq(s.most_used(45, 1), ["A(5)"])
    check_eq(s.returned(1_000), ["p0", "p1", "p2", "p3", "p4", "p5"])


def test_names_of_waiting_parcels():
    s = ParcelStation({"A": 1, "B": 2})
    s.store(0, "x", 1)
    s.store(0, "y", 2)
    s.store_or_wait(0, "w", 2)
    s.collect(1, "x")
    check_eq(s.store(1, "w", 1), None)
    check_eq(s.store_or_wait(1, "w", 1), None)
    check_eq(s.store_or_wait(1, "y", 1), None)
    check_eq(s.store(1, "z", 1), "A")
    s.collect(2, "y")
    check_eq(s.find(2, "w"), "B")


# Goes from second to second, as slowly and simply as possible.
def test_compare_with_a_simple_simulation():
    rng = random.Random(5)
    for _ in range(40):
        sizes = {f"L{i}": rng.randrange(1, 5) for i in range(4)}
        s = ParcelStation(sizes)
        inside, waiting, back, used = {}, [], [], dict.fromkeys(sizes, 0)
        number, now = 0, 0

        def put(parcel, locker, keep, moment):
            nonlocal number
            number += 1
            used[locker] += 1
            inside[parcel] = (locker, None if keep is None else moment + keep, number)

        def free(parcel, moment):
            locker = inside.pop(parcel)[0]
            for request in waiting:
                if request[1] <= sizes[locker]:
                    waiting.remove(request)
                    put(request[0], locker, request[2], moment)
                    break

        for _ in range(150):
            target = now + rng.randrange(0, 8)
            while now < target:
                now += 1
                for parcel in sorted((p for p, v in inside.items() if v[1] == now), key=lambda p: inside[p][2]):
                    back.append(parcel)
                    free(parcel, now)
            parcel, choice = f"p{rng.randrange(14)}", rng.random()
            names = [w[0] for w in waiting]
            if choice < 0.6:
                size, keep, wait = rng.randrange(1, 6), rng.choice([None, 1, 3, 15]), rng.random() < 0.8
                taken = {v[0] for v in inside.values()}
                fits = [(z, n) for n, z in sizes.items() if n not in taken and z >= size]
                known = parcel in inside or parcel in names
                expected = min(fits)[1] if fits and not known else None
                check_eq((s.store_or_wait if wait else s.store)(now, parcel, size, keep), expected)
                if expected:
                    put(parcel, expected, keep, now)
                elif wait and not known and size <= max(sizes.values()):
                    waiting.append((parcel, size, keep))
            elif choice < 0.75:
                check_eq(s.collect(now, parcel), parcel in inside)
                if parcel in inside:
                    free(parcel, now)
            elif choice < 0.8:
                check_eq(s.cancel(now, parcel), parcel in names)
                waiting = [w for w in waiting if w[0] != parcel]
            elif choice < 0.9:
                check_eq(s.find(now, parcel),
                         inside[parcel][0] if parcel in inside else "waiting" if parcel in names else "unknown")
            else:
                check_eq(s.returned(now), back)
                order = sorted(used, key=lambda n: (-used[n], n))
                check_eq(s.most_used(now, 9), [f"{n}({used[n]})" for n in order])
