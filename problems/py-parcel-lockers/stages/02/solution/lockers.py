class ParcelStation:
    def __init__(self, lockers: dict[str, int]):
        """lockers: the name of every locker and its size."""
        self._size = dict(lockers)
        # The smallest locker first, and equal ones by name.
        self._order = sorted(self._size, key=lambda name: (self._size[name], name))
        self._parcel_in = {}  # locker -> parcel
        self._locker_of = {}  # parcel -> locker
        self._used = dict.fromkeys(self._size, 0)

    def store(self, time: int, parcel: str, size: int) -> str | None:
        """Puts a parcel into a locker. Returns the name of the locker."""
        if parcel in self._locker_of:
            return None
        locker = self._free_locker(size)
        if locker is not None:
            self._parcel_in[locker] = parcel
            self._locker_of[parcel] = locker
            self._used[locker] += 1
        return locker

    def collect(self, time: int, parcel: str) -> bool:
        """Somebody picks up a parcel. Returns whether it was there."""
        locker = self._locker_of.pop(parcel, None)
        if locker is None:
            return False
        del self._parcel_in[locker]
        return True

    def most_used(self, count: int) -> list[str]:
        """The lockers that had the most parcels, for example "A(3)"."""
        names = sorted(self._used, key=lambda name: (-self._used[name], name))
        return [f"{name}({self._used[name]})" for name in names[:count]]

    def _free_locker(self, size: int) -> str | None:
        """The smallest free locker that is large enough."""
        return next((name for name in self._order
                     if self._size[name] >= size and name not in self._parcel_in), None)
