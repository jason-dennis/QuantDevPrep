We store millions of handles in messages, and 8 bytes per handle are too much. Now a handle must fit into 4 bytes: 24 bits for the index and 8 bits for the generation.

# What to build

- Change `Handle` so that `sizeof(Handle) == 4`. You may change its members completely. It must still be possible to create it with `Handle{}`, to copy it, and to compare it with `==`. Nothing else is used from outside.
- Handles of different objects must never be equal, not even if one of the objects was erased long ago. No handle of an object is equal to `Handle{}`.
- `insert` throws `std::length_error` if there is no index left for a new object.
- Everything from stages 1 and 2 still works.

# The difficult part

8 bits have only 256 different values. If the same slot is used again and again, it soon runs out of new generations. If you simply started again with the first one, a very old handle would suddenly be valid again and point to the wrong object.

This must never happen: an old handle stays invalid forever. Think about what to do with a slot whose generations are used up. I do not mind if we lose a little memory.

# Example

```
SlotMap<int> m;
Handle first = m.insert(0);
m.erase(first);
repeat 2000 times: m.erase(m.insert(1));
m.get(first)  -> nullptr
```
