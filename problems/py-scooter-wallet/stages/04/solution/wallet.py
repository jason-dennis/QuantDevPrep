from bisect import bisect_right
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
    # (time, balance) after each change
    history: list[tuple[int, int]] = field(default_factory=list)


class Wallets:
    def __init__(self):
        self._accounts: dict[str, _Account] = {}
        self._holds: dict[str, _Hold] = {}
        # All rides last equally long, so the first one here is also over first.
        self._order: deque[str] = deque()
        self._count = 0
        self._closed: dict[str, list[tuple[int, int | None]]] = {}

    def open(self, time, name):
        """Returns whether the account is new."""
        self._release(time)
        if name in self._accounts:
            return False
        self._accounts[name] = _Account()
        self._change(time, name, 0)
        return True

    def add(self, time, name, amount):
        """Returns the new balance, or None."""
        self._release(time)
        if name not in self._accounts:
            return None
        return self._change(time, name, amount)

    def pay(self, time, name, amount):
        """Returns the new balance, or None."""
        self._release(time)
        account = self._accounts.get(name)
        if account is None or account.balance < amount:
            return None
        account.spent += amount
        return self._change(time, name, -amount)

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
        self._change(time, name, -amount)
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
        return self._change(time, name, hold.amount - price)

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
            # At the moment when it ended, not now.
            self._change(hold.ends, hold.name, hold.amount)

    def merge(self, time, name, other):
        """Moves everything from other to name and closes other."""
        self._release(time)
        if name == other or name not in self._accounts or other not in self._accounts:
            return False
        for hold in self._holds.values():
            if hold.name == other:
                hold.name = name
        old = self._accounts.pop(other)
        self._closed.setdefault(other, []).extend([*old.history, (time, None)])
        self._accounts[name].spent += old.spent
        self._change(time, name, old.balance)
        return True

    def balance_at(self, time, name, at):
        """The balance at an earlier moment, or None."""
        self._release(time)
        history = list(self._closed.get(name, []))
        if name in self._accounts:
            history += self._accounts[name].history
        position = bisect_right(history, at, key=lambda entry: entry[0])
        return history[position - 1][1] if position else None

    def _change(self, time, name, amount):
        account = self._accounts[name]
        account.balance += amount
        account.history.append((time, account.balance))
        return account.balance
