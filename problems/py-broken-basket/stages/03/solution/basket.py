from dataclasses import dataclass
from typing import NamedTuple


@dataclass(frozen=True)
class PercentOff:
    """This percentage off everything that is left to pay."""

    percent: int

    def parts(self, items, left):
        return [("percent off", left - _percent_of(left, 100 - self.percent))]


@dataclass(frozen=True)
class Voucher:
    """A fixed amount off if the items cost at least `minimum`."""

    value: int
    minimum: int = 0

    def parts(self, items, left):
        full = sum(price * count for price, count in items.values())
        return [("voucher", self.value if full >= self.minimum else 0)]


@dataclass(frozen=True)
class ThreeForTwo:
    """Of every three pieces of this item, one is free."""

    name: str

    def parts(self, items, left):
        price, count = items.get(self.name, (0, 0))
        return [(f"three for two: {self.name}", price * (count // 3))]


class Line(NamedTuple):
    text: str
    amount: int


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

    def receipt(self):
        """All lines of the receipt. The sum of their amounts is the total."""
        lines = [Line(f"{count} x {name}", price * count) for name, (price, count) in self.items.items()]
        left = sum(line.amount for line in lines)
        for discount in self.discounts:
            for text, amount in discount.parts(self.items, left):
                # Nobody gets money back.
                amount = min(left, amount)
                if amount > 0:
                    lines.append(Line(text, -amount))
                    left -= amount
        return lines

    def total(self):
        """The price of everything in cents, after all discounts."""
        return sum(line.amount for line in self.receipt())

    def merge(self, other):
        """Puts everything from the other basket into this one. The other one does not change."""
        # list(), because other can be this basket.
        for name, (price, count) in list(other.items.items()):
            self.add(name, price, count)
        self.notes += other.notes
