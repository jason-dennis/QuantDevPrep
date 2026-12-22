import heapq
from collections import OrderedDict
from dataclasses import dataclass


@dataclass(frozen=True)
class _Stay:
    """One parcel in one locker. The number identifies it, because names are used again."""
    locker: str
    number: int


@dataclass(frozen=True)
class _Request:
    parcel: str
    size: int
    keep_for: int | None


class ParcelStation:
    def __init__(self, lockers: dict[str, int]):
        """lockers: the name of every locker and its size."""
        self._size = dict(lockers)
        # The smallest locker first, and equal ones by name.
        self._order = sorted(self._size, key=lambda name: (self._size[name], name))
        self._parcel_in = {}  # locker -> parcel
        self._stays = {}  # parcel -> stay
        self._numbers = 0
        self._ends = []  # heap of (time, number, parcel)
        self._returned = []
        self._used = dict.fromkeys(self._size, 0)
        self._waiting = OrderedDict()  # parcel -> request, the oldest one first

    def store(self, time: int, parcel: str, size: int, keep_for: int | None = None) -> str | None:
        """Puts a parcel into a locker. Returns the name of the locker."""
        self._advance(time)
        if parcel in self._stays or parcel in self._waiting:
            return None
        locker = self._free_locker(size)
        if locker is not None:
            self._put(time, parcel, locker, keep_for)
        return locker

    def collect(self, time: int, parcel: str) -> bool:
        """Somebody picks up a parcel. Returns whether it was there."""
        self._advance(time)
        if parcel not in self._stays:
            return False
        self._give_to_waiting(time, self._take_out(parcel))
        return True

    def returned(self, time: int) -> list[str]:
        """All parcels that went back so far, in this order."""
        self._advance(time)
        return list(self._returned)

    def store_or_wait(self, time: int, parcel: str, size: int, keep_for: int | None = None) -> str | None:
        """Like store, but the parcel waits if there is no locker for it."""
        self._advance(time)
        if parcel in self._stays or parcel in self._waiting:
            return None
        locker = self._free_locker(size)
        if locker is not None:
            self._put(time, parcel, locker, keep_for)
        elif size <= max(self._size.values(), default=0):
            self._waiting[parcel] = _Request(parcel, size, keep_for)
        return locker

    def cancel(self, time: int, parcel: str) -> bool:
        """The parcel does not wait any more. Returns whether it was waiting."""
        self._advance(time)
        return self._waiting.pop(parcel, None) is not None

    def find(self, time: int, parcel: str) -> str:
        """The name of the locker, "waiting" or "unknown"."""
        self._advance(time)
        if parcel in self._stays:
            return self._stays[parcel].locker
        return "waiting" if parcel in self._waiting else "unknown"

    def most_used(self, time: int, count: int) -> list[str]:
        """The lockers that had the most parcels, for example "A(3)"."""
        self._advance(time)
        names = sorted(self._used, key=lambda name: (-self._used[name], name))
        return [f"{name}({self._used[name]})" for name in names[:count]]

    def _free_locker(self, size: int) -> str | None:
        """The smallest free locker that is large enough."""
        return next((name for name in self._order
                     if self._size[name] >= size and name not in self._parcel_in), None)

    def _put(self, time: int, parcel: str, locker: str, keep_for: int | None) -> None:
        self._numbers += 1
        self._parcel_in[locker] = parcel
        self._stays[parcel] = _Stay(locker, self._numbers)
        self._used[locker] += 1
        if keep_for is not None:
            heapq.heappush(self._ends, (time + keep_for, self._numbers, parcel))

    def _take_out(self, parcel: str) -> str:
        """Returns the locker that is free now."""
        locker = self._stays.pop(parcel).locker
        del self._parcel_in[locker]
        return locker

    def _advance(self, time: int) -> None:
        """Everything that happened since the last call, in the right order."""
        while self._ends and self._ends[0][0] <= time:
            end, number, parcel = heapq.heappop(self._ends)
            stay = self._stays.get(parcel)
            if stay is None or stay.number != number:
                continue  # it was collected before
            self._returned.append(parcel)
            self._give_to_waiting(end, self._take_out(parcel))

    def _give_to_waiting(self, time: int, locker: str) -> None:
        """The first waiting parcel that fits gets the free locker."""
        for request in self._waiting.values():
            if request.size <= self._size[locker]:
                del self._waiting[request.parcel]
                self._put(time, request.parcel, locker, request.keep_for)
                return
