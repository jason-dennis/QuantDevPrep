class Strategy:
    def __init__(self, shares: int, minutes: int):
        self.minutes = minutes

    def sell(self, minute: int, price: float, last_volume: float, left: int) -> int:
        """How many shares to sell in this minute."""
        return 0
