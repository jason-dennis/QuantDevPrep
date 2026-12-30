class Train:
    def __init__(self, seats: int, stops: int):
        # For each seat and each part between two stops: whether somebody sits there
        self._taken = [[False] * (stops - 1) for _ in range(seats)]
        self._bookings: dict[str, tuple[int, int, int]] = {}

    def book(self, name: str, start: int, end: int) -> int | None:
        """Books a seat from one stop to another and returns its number, or None if there is none."""
        if name in self._bookings:
            return None
        for number, seat in enumerate(self._taken, 1):
            if not any(seat[start:end]):
                self._bookings[name] = (number, start, end)
                seat[start:end] = [True] * (end - start)
                return number
        return None

    def cancel(self, name: str) -> bool:
        """Gives the seat back. False if this passenger has no booking."""
        if name not in self._bookings:
            return False
        number, start, end = self._bookings.pop(name)
        self._taken[number - 1][start:end] = [False] * (end - start)
        return True
