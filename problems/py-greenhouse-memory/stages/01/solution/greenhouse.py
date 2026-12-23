class Greenhouse:
    def __init__(self):
        self._rooms: dict[str, dict[str, str]] = {}

    def set(self, room, key, value):
        """Stores a value. Returns the old one or None."""
        entries = self._rooms.setdefault(room, {})
        old = entries.get(key)
        entries[key] = value
        return old

    def get(self, room, key):
        """The value, or None."""
        return self._rooms.get(room, {}).get(key)

    def remove(self, room, key):
        """Returns whether there was something to remove."""
        return self._rooms.get(room, {}).pop(key, None) is not None
