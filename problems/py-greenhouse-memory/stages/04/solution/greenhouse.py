from bisect import bisect_right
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
        # One backup is (time, {room: {key: (value, remaining time or None)}}).
        self._backups: list[tuple[int, dict]] = []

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

    def backup(self, time):
        """Saves everything. Returns the number of rooms with entries."""
        saved = {}
        for room in self._rooms:
            entries = self._entries(time, room)
            if entries:
                saved[room] = {k: (e.value, None if e.ends is None else e.ends - time) for k, e in entries.items()}
        self._backups.append((time, saved))
        return len(saved)

    def restore(self, time, backup_time):
        """Goes back to the last backup that is not later than backup_time."""
        position = bisect_right(self._backups, backup_time, key=lambda b: b[0])
        if position == 0:
            return False
        _, saved = self._backups[position - 1]
        self._rooms = {
            room: {k: _Entry(value, None if left is None else time + left) for k, (value, left) in entries.items()}
            for room, entries in saved.items()
        }
        return True

    def _entries(self, time, room):
        return {key: entry for key, entry in self._rooms.get(room, {}).items() if entry.is_there(time)}
