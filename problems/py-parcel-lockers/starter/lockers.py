class ParcelStation:
    def __init__(self, lockers: dict[str, int]):
        """lockers: the name of every locker and its size."""

    def store(self, time: int, parcel: str, size: int) -> str | None:
        """Puts a parcel into a locker. Returns the name of the locker."""
        return None

    def collect(self, time: int, parcel: str) -> bool:
        """Somebody picks up a parcel. Returns whether it was there."""
        return False
