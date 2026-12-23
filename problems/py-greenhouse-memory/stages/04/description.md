# The story

A new gardener has changed all settings by mistake. If only we could go back to yesterday! So the database can now save its whole state and return to it later.

# What to build

- `backup(time)` saves everything that is there at this moment. It returns the number of rooms with at least one setting.
- `restore(time, backup_time)` goes back to an old state. It uses the last backup whose time is not later than `backup_time`. If several have this time, it is the one that was made last. It returns `True`, or `False` if there is no such backup. Then nothing changes.

# How `restore` works

- Everything that is stored now is thrown away. After that, exactly the settings of the backup are there.
- A setting that had 7 minutes left at the time of the backup has 7 minutes left again, counted from the time of `restore`. A setting that was valid forever is valid forever again.
- Backups are never deleted. The same backup can be used many times, and changes after `restore` do not change it.

# Example

```
g.set(0, "roses", "light", "90", 10)
g.set(0, "beans", "water", "3")
g.backup(4)                       -> 2
g.set(5, "beans", "water", "0")   -> "3"
g.restore(100, 50)                -> True
g.get(100, "beans", "water")      -> "3"
g.get(105, "roses", "light")      -> "90"
g.get(106, "roses", "light")      -> None
g.restore(107, 3)                 -> False
```

At the time of the backup, the light had 6 minutes left. So after the restore at 100, it is there until 105.

# What I will ask

- There is a backup every minute, but very few settings change. How can you save memory?
- What would change if you had to answer: "what was the value yesterday at 3 o'clock"?
