# This code was written in a hurry. Customers complain about it.


class Basket:
    items = {}

    def __init__(self, notes=[]):
        self.notes = notes

    def add(self, name, price, count=1):
        """price is in cents. Adding the same item again increases its count."""
        if name in self.items:
            self.items[name][1] = count
        self.items[name] = [price, count]

    def remove_expensive(self, limit):
        """Removes all items that cost more than limit for one piece. Returns their names."""
        removed = []
        for name in self.items:
            if self.items[name][0] > limit:
                del self.items[name]
                removed.append(name)
        return removed

    def count(self):
        """The number of all pieces."""
        return len(self.items)

    def total(self, percent_off=None):
        """The price of everything in cents. percent_off is a whole number from 0 to 100."""
        total = 0
        for price, count in self.items.values():
            total += price * count
        if percent_off:
            total = int(total * (1 - percent_off / 100))
        return total or None

    def merge(self, other):
        """Puts everything from the other basket into this one. The other one does not change."""
        self.items.update(other.items)
        self.notes += other.notes
