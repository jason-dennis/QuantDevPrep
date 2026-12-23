from collections import deque
from dataclasses import dataclass, field


@dataclass
class _Hold:
    name: str
    amount: int
    ends: int


@dataclass
class _Account:
    balance: int = 0
    spent: int = 0


class Wallets:
    def __init__(self):
        self._accounts: dict[str, _Account] = {}
        self._holds: dict[str, _Hold] = {}
        # All rides last equally long, so the first one here is also over first.
        self._order: deque[str] = deque()
        self._count = 0

    def open(self, time, name):
        """Returns whether the account is new."""
        self._release(time)
        if name in self._accounts:
            return False
        self._accounts[name] = _Account()
        return True

    def add(self, time, name, amount):
        """Returns the new balance, or None."""
        self._release(time)
        if name not in self._accounts:
            return None
        account = self._accounts[name]
        account.balance += amount
        return account.balance

    def pay(self, time, name, amount):
        """Returns the new balance, or None."""
        self._release(time)
        account = self._accounts.get(name)
        if account is None or account.balance < amount:
            return None
        account.balance -= amount
        account.spent += amount
        return account.balance

    def top(self, time, count):
        """The customers who have paid the most, as name(amount)."""
        self._release(time)
        ranking = sorted(self._accounts.items(), key=lambda item: (-item[1].spent, item[0]))
        return [f"{name}({account.spent})" for name, account in ranking[:count]]

    HOLD_MINUTES = 60

    def start_ride(self, time, name, amount):
        """Reserves money. Returns the name of the ride, or None."""
        self._release(time)
        account = self._accounts.get(name)
        if account is None or account.balance < amount:
            return None
        account.balance -= amount
        self._count += 1
        ride = f"ride{self._count}"
        self._holds[ride] = _Hold(name, amount, time + self.HOLD_MINUTES)
        self._order.append(ride)
        return ride

    def end_ride(self, time, name, ride, price):
        """Pays the price out of the reserved money. Returns the new balance, or None."""
        self._release(time)
        hold = self._holds.get(ride)
        if hold is None or hold.name != name or price > hold.amount:
            return None
        del self._holds[ride]
        account = self._accounts[name]
        account.spent += price
        account.balance += hold.amount - price
        return account.balance

    def _release(self, time):
        """Gives back the money of all rides that have taken too long."""
        while self._order:
            ride = self._order[0]
            hold = self._holds.get(ride)
            if hold is not None and hold.ends > time:
                break
            self._order.popleft()
            if hold is None:
                continue  # ended by the customer
            del self._holds[ride]
            self._accounts[hold.name].balance += hold.amount
