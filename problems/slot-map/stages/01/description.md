A handle contains the index of a slot and a generation number. The slot counts how often it was given away. If the numbers differ, the handle is old.

# What I need

- `insert(value)` stores the value and returns a handle.
- `get(handle)` returns a pointer to the value, or `nullptr` if the object was erased. It must also be `nullptr` if the slot is already used by a different object.
- `erase(handle)` removes the object. It returns `false` if the handle is no longer valid.
- `size()` is the number of objects.
- A default-constructed `Handle` is never valid.
- All operations take constant time on average, and slots are used again after an erase.
- `T` can be a type that can only be moved, such as `std::unique_ptr`.

# Example

```
SlotMap<std::string> m;
Handle a = m.insert("first");
m.erase(a);
Handle b = m.insert("second");   // probably in the same slot
m.get(a)  -> nullptr
*m.get(b) -> "second"
```
