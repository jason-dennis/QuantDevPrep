from dataclasses import dataclass


@dataclass(frozen=True)
class PercentOff:
    """This percentage off everything that is left to pay."""

    percent: int

    def amount(self, items, left):
        return left - _percent_of(left, 100 - self.percent)


@dataclass(frozen=True)
class Voucher:
    """A fixed amount off if the items cost at least `minimum`."""

    value: int
    minimum: int = 0

    def amount(self, items, left):
        full = sum(price * count for price, count in items.values())
        return self.value if full >= self.minimum else 0


@dataclass(frozen=True)
class ThreeForTwo:
    """Of every three pieces of this item, one is free."""

    name: str

    def amount(self, items, left):
        price, count = items.get(self.name, (0, 0))
        return price * (count // 3)


def _percent_of(amount, percent):
    # Whole numbers only, and rounded down.
    return amount * percent // 100


class Basket:
    def __init__(self, notes=None):
        self.notes = list(notes) if notes is not None else []
        self.items = {}
        self.discounts = []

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

    def add_discount(self, discount):
        """Discounts are used in the order in which they were added."""
        self.discounts.append(discount)

    def total(self):
        """The price of everything in cents, after all discounts."""
        left = sum(price * count for price, count in self.items.values())
        for discount in self.discounts:
            left -= min(left, discount.amount(self.items, left))
        return left

    def merge(self, other):
        """Puts everything from the other basket into this one. The other one does not change."""
        # list(), because other can be this basket.
        for name, (price, count) in list(other.items.items()):
            self.add(name, price, count)
        self.notes += other.notes
