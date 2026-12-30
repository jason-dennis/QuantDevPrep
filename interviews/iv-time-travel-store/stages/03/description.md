# What is new

Somebody wants to change ten settings together. If the seventh one fails, the first six must be taken back. And the store has become so large that very old changes must go.

- `begin()` opens a group of changes. Groups can be inside each other.
- `rollback()` takes back everything that has happened since the last open `begin`, and closes this group. It returns `false` if no group is open.
- `commit()` closes the last open group and keeps its changes. It returns `false` if no group is open.
- `forget(time)` throws away all changes that are not needed any more to answer questions about `time` and later. It is only called when no group is open.

# The rules

- Within a group, `get`, `keys` and `history` already see the changes.
- If an inner group is committed, and then the outer one is rolled back, the changes of the inner one are also gone.
- After a rollback, everything is as before: also a change that was replaced by another one at the same time.
- A rollback must not depend on the size of the store, only on the number of changes in the group.
- After `forget(time)`, `get` and `keys` give the same answers as before for `time` and later. If the first remaining change of a key would be an erase at `time` or before, this one is thrown away too. A key without any change is gone.

# Example

```
s.set("a", "1", 10)
s.begin()
s.set("a", "2", 10)
s.begin()
s.set("a", "3", 20)
s.commit()       -> true
s.get("a", 20)   -> "3"
s.rollback()     -> true
s.get("a", 20)   -> "1"
s.rollback()     -> false
```

With changes at 10, 20 and 30, `forget(25)` throws away only the one at 10. The value at 25 comes from the change at 20.

# What I will ask

- You could also copy the whole store at `begin`. When would this be better?
