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

    def show(self, room, prefix=""):
        """All entries of a room whose key begins with prefix, as key=value."""
        return [f"{key}={value}" for key, value in sorted(self._rooms.get(room, {}).items()) if key.startswith(prefix)]

    def largest_rooms(self, count):
        """The names of the rooms with the most entries."""
        rooms = [room for room, entries in self._rooms.items() if entries]
        return sorted(rooms, key=lambda room: (-len(self._rooms[room]), room))[:count]
