class Strategy:
    def __init__(self, sources: int):
        self.sources = sources

    def estimate(self, prices: list[float | None]) -> float:
        """What you think the true price is now. None: this source says nothing in this step."""
        return 100
