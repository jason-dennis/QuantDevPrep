from dataclasses import dataclass


@dataclass
class _Entry:
    value: str
    ends: int | None  # the first moment at which it is gone, or None for never

    def is_there(self, time):
        return self.ends is None or time < self.ends


class Greenhouse:
    def __init__(self):
        self._rooms: dict[str, dict[str, _Entry]] = {}

    def set(self, time, room, key, value, lasts=None):
        """Stores a value. Returns the old one or None."""
        old = self.get(time, room, key)
        ends = None if lasts is None else time + lasts
        self._rooms.setdefault(room, {})[key] = _Entry(value, ends)
        return old

    def get(self, time, room, key):
        """The value, or None."""
        entry = self._rooms.get(room, {}).get(key)
        return entry.value if entry and entry.is_there(time) else None

    def remove(self, time, room, key):
        """Returns whether there was something to remove."""
        entry = self._rooms.get(room, {}).pop(key, None)
        return entry is not None and entry.is_there(time)

    def show(self, time, room, prefix=""):
        """All entries of a room whose key begins with prefix, as key=value."""
        entries = self._entries(time, room)
        return [f"{key}={entry.value}" for key, entry in sorted(entries.items()) if key.startswith(prefix)]

    def largest_rooms(self, time, count):
        """The names of the rooms with the most entries."""
        sizes = {room: len(self._entries(time, room)) for room in self._rooms}
        rooms = [room for room, size in sizes.items() if size]
        return sorted(rooms, key=lambda room: (-sizes[room], room))[:count]

    def _entries(self, time, room):
        return {key: entry for key, entry in self._rooms.get(room, {}).items() if entry.is_there(time)}
