# The story

A company has many greenhouses. Each one has rooms, and each room has settings, for example the temperature. We need a small database for that. It only lives in the memory of the program.

This problem has four stages, like many online assessments. In each stage, you get new methods, and the old ones must still work. Read each stage, but do not try to guess the next one.

# What to build

Write the class `Greenhouse`. All names and values are texts.

- `Greenhouse()` creates an empty database.
- `set(room, key, value)` stores a value. `room` is the name of the room, `key` is the name of the setting, and `value` is its value. If the room does not exist yet, it is created. If the setting already has a value, it is replaced. The method returns the old value, or `None` if there was none.
- `get(room, key)` returns the value, or `None` if the room or the setting does not exist.
- `remove(room, key)` removes a setting. It returns `True`, or `False` if it did not exist.

# The rules

- The same key in two rooms is two different settings.
- An empty text is a normal value and a normal name.

# Example

```
g = Greenhouse()
g.set("tomatoes", "temperature", "22")   -> None
g.set("tomatoes", "temperature", "24")   -> "22"
g.get("tomatoes", "temperature")         -> "24"
g.get("roses", "temperature")            -> None
g.remove("tomatoes", "temperature")      -> True
g.remove("tomatoes", "temperature")      -> False
```

# What I will ask

How did you store the data, and which other ways are there?
