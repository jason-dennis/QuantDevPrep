class Train:
    def __init__(self, seats: int, stops: int):
        self.seats = seats
        self.stops = stops

    def book(self, name: str, start: int, end: int) -> int | None:
        """Books a seat from one stop to another and returns its number, or None if there is none."""
        return None

    def cancel(self, name: str) -> bool:
        """Gives the seat back. False if this passenger has no booking."""
        return False
