Once per tick, we go through all objects in the map. If there are gaps between them in memory, the processor loads memory for nothing. So the objects should lie directly next to each other.

# What to build

Add two methods to `SlotMap`:

```
std::span<T> values()
void reserve(std::size_t count)
```

- `values()` returns all objects that are in the map, next to each other in memory and without gaps. Their order is not important. The objects can be changed through the span. The span may become invalid with the next `insert` or `erase`.
- `reserve(count)` prepares memory for `count` objects. After that, `insert` does not move the existing objects as long as the map has at most `count` of them.

# What stays the same

- `erase` still takes constant time. It must not shift all the objects behind the gap.
- `erase` may move other objects in memory. The handles of these objects must stay valid.
- Everything from stage 1 still works.

# Example

```
SlotMap<int> m;
Handle a = m.insert(10);
Handle b = m.insert(20);
Handle c = m.insert(30);
m.erase(a);
m.values()  -> 20 and 30, in any order
*m.get(b)   -> 20
*m.get(c)   -> 30
```

If your solution for stage 1 already works like this, you were lucky, or you planned ahead.
