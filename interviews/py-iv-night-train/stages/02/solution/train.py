class Train:
    def __init__(self, seats: int, stops: int):
        # For each seat and each part between two stops: whether somebody sits there
        self._taken = [[False] * (stops - 1) for _ in range(seats)]
        self._bookings: dict[str, list[tuple[int, int, int]]] = {}

    def book(self, name: str, start: int, end: int) -> int | None:
        """Books a seat from one stop to another and returns its number, or None if there is none."""
        if self._is_known(name):
            return None
        seat, reach = self._best_seat(start, end)
        if reach < end:
            return None
        self._sit(name, [(seat, start, end)])
        return seat

    def book_with_changes(self, name: str, start: int, end: int) -> list[tuple[int, int, int]] | None:
        """Books a trip with as few changes as possible: a list of seat, start and end."""
        if self._is_known(name):
            return None
        trip = self._find_trip(start, end)
        if trip is not None:
            self._sit(name, trip)
        return trip

    def cancel(self, name: str) -> bool:
        """Gives all seats of this passenger back. False if there is no booking."""
        if name not in self._bookings:
            return False
        self._stand_up(name)
        return True

    def _is_known(self, name: str) -> bool:
        return name in self._bookings

    def _best_seat(self, start: int, end: int) -> tuple[int, int]:
        """The seat that stays free the longest from this stop on, and until where."""
        best, best_reach = 0, start
        for number, seat in enumerate(self._taken, 1):
            reach = start
            while reach < end and not seat[reach]:
                reach += 1
            if reach > best_reach:
                best, best_reach = number, reach
        return best, best_reach

    def _find_trip(self, start: int, end: int) -> list[tuple[int, int, int]] | None:
        # Staying on the seat that is free the longest never leads to more changes.
        trip = []
        while start < end:
            seat, reach = self._best_seat(start, end)
            if reach == start:
                return None
            trip.append((seat, start, reach))
            start = reach
        return trip

    def _sit(self, name: str, trip: list[tuple[int, int, int]]) -> None:
        self._bookings[name] = list(trip)
        for seat, start, end in trip:
            self._taken[seat - 1][start:end] = [True] * (end - start)

    def _stand_up(self, name: str) -> None:
        for seat, start, end in self._bookings.pop(name):
            self._taken[seat - 1][start:end] = [False] * (end - start)
