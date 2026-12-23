class _Account:
    def __init__(self):
        self.balance = 0
        self.spent = 0


class Wallets:
    def __init__(self):
        self._accounts: dict[str, _Account] = {}

    def open(self, time, name):
        """Returns whether the account is new."""
        if name in self._accounts:
            return False
        self._accounts[name] = _Account()
        return True

    def add(self, time, name, amount):
        """Returns the new balance, or None."""
        if name not in self._accounts:
            return None
        account = self._accounts[name]
        account.balance += amount
        return account.balance

    def pay(self, time, name, amount):
        """Returns the new balance, or None."""
        account = self._accounts.get(name)
        if account is None or account.balance < amount:
            return None
        account.balance -= amount
        account.spent += amount
        return account.balance

    def top(self, time, count):
        """The customers who have paid the most, as name(amount)."""
        ranking = sorted(self._accounts.items(), key=lambda item: (-item[1].spent, item[0]))
        return [f"{name}({account.spent})" for name, account in ranking[:count]]
