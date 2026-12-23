class Basket:
    def __init__(self, notes=None):
        self.notes = list(notes) if notes is not None else []
        self.items = {}

    def add(self, name, price, count=1):
        """price is in cents. Adding the same item again increases its count."""
        old = self.items[name][1] if name in self.items else 0
        self.items[name] = [price, old + count]

    def remove_expensive(self, limit):
        """Removes all items that cost more than limit for one piece. Returns their names."""
        removed = [name for name, (price, _) in self.items.items() if price > limit]
        for name in removed:
            del self.items[name]
        return removed

    def count(self):
        """The number of all pieces."""
        return sum(count for _, count in self.items.values())

    def total(self, percent_off=None):
        """The price of everything in cents. percent_off is a whole number from 0 to 100."""
        total = sum(price * count for price, count in self.items.values())
        # Whole numbers only, because floats are not exact.
        return total * (100 - (percent_off or 0)) // 100

    def merge(self, other):
        """Puts everything from the other basket into this one. The other one does not change."""
        # list(), because other can be this basket.
        for name, (price, count) in list(other.items.items()):
            self.add(name, price, count)
        self.notes += other.notes
