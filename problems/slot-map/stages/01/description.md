Write the class template `SlotMap<T>`. It stores objects of type `T`. When you insert an object, you get a small value back, a handle. Later you use the handle to find the object or to remove it.

A handle is safer than a pointer: if its object is gone, the map notices it.

# How handles work

The map keeps its objects in numbered places, called slots. After an object was erased, its slot is used again for a new object. So the number of the slot is not enough to recognise an object. A handle therefore has two parts:

- `index`: the number of the slot.
- `generation`: a number that is different every time the slot gets a new object.

The slot remembers its current generation. If it differs from the one in the handle, the handle is old, and its object no longer exists.

# What to build

- `insert(value)` stores the value and returns its handle.
- `get(handle)` returns a pointer to the object of this handle. It returns `nullptr` if this object was erased, even if another object uses the same slot now. The object can be changed through the pointer. The pointer may become invalid with the next `insert` or `erase`, but the handle does not.
- `erase(handle)` removes and destroys the object of this handle and returns `true`. It returns `false` and changes nothing if the handle is no longer valid.
- `size()` is the number of objects in the map.

# The rules

- `Handle{}`, a handle that was created without a map, is never valid. `get` returns `nullptr` for it, and `erase` returns `false`.
- Handles are only used with the map that created them.
- Slots of erased objects are used again, so the memory does not grow forever.
- All operations take constant time on average.
- `T` may be a type that can be moved but not copied, such as `std::unique_ptr`.

# Example

```
SlotMap<std::string> m;
Handle a = m.insert("first");
*m.get(a)   -> "first"
m.erase(a)  -> true
// probably in the same slot as "first"
Handle b = m.insert("second");
m.get(a)    -> nullptr
m.erase(a)  -> false
*m.get(b)   -> "second"
m.size()    -> 1
```
