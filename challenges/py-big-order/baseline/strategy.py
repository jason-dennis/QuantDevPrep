class Strategy:
    """The same number of shares every minute."""

    def __init__(self, shares: int, minutes: int):
        self.minutes = minutes

    def sell(self, minute: int, price: float, last_volume: float, left: int) -> int:
        return -(-left // (self.minutes - minute))
